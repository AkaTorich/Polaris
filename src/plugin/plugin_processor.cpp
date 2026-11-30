#include "plugin_processor.h"

#include "engine/calibration.h"
#include "ui/plugin_editor.h"

namespace polaris
{
    namespace
    {
        constexpr const char* kStateTag = "Polaris";
        // The project's mark of the output level it was saved with (the buses' volts at full scale). A project
        // without it was saved while a single voice came out 18 dB quieter (line::kBusVoltsBefore).
        constexpr const char* kLevelMark = "busVolts";
    }

    juce::AudioProcessor::BusesProperties PolarisProcessor::buses()
    {
        // LEFT and RIGHT; the instrument takes no sound in
        return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    }

    PolarisProcessor::PolarisProcessor()
        : juce::AudioProcessor (buses()),
          apvts (*this, nullptr, kStateTag, createParameterLayout())
    {
        reader.attach (apvts);
        store->addListener (this);
    }

    PolarisProcessor::~PolarisProcessor()
    {
        store->removeListener (this);
    }

    void PolarisProcessor::placesMoved (int at, int by)
    {
        // a place held by number stays on its preset; when the one in use is taken out, the panel plays as it stands
        if (presetIndex < 0)
            return;
        if (by > 0)
            presetIndex += presetIndex >= at ? by : 0;
        else if (presetIndex >= at - by)
            presetIndex += by;
        else if (presetIndex >= at)
            presetIndex = -1;
    }

    bool PolarisProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    }

    void PolarisProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        preparedRate = juce::jmax (8000.0, sampleRate);
        right.setSize (1, juce::jmax (1, samplesPerBlock));
        prepareEngine();
    }

    void PolarisProcessor::prepareEngine()
    {
        preparedPrecision = precision.load();
        engine.prepare (preparedRate, Engine::oversampleFor (preparedRate, preparedPrecision > 0));
        engine.setSettings (reader.settings());
    }

    void PolarisProcessor::handle (const juce::MidiMessage& message, int sample)
    {
        if (message.isNoteOn())
            engine.noteOn (message.getNoteNumber(), message.getFloatVelocity(), sample);
        else if (message.isNoteOff())
            engine.noteOff (message.getNoteNumber(), sample);
        else if (message.isPitchWheel())
        {
            const float value = (float) (message.getPitchWheelValue() - 8192) / 8192.0f;
            engine.pitchWheel (value);
            bendLever.store (value, std::memory_order_relaxed);
        }
        else if (message.isControllerOfType (1))
        {
            const float value = (float) message.getControllerValue() / 127.0f;
            engine.modWheel (value);
            modLever.store (value, std::memory_order_relaxed);
        }
        else if (message.isSustainPedalOn())
            engine.sustain (true, sample);
        else if (message.isSustainPedalOff())
            engine.sustain (false, sample);
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            engine.allNotesOff (sample);
    }

    void PolarisProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();
        if (numSamples <= 0 || buffer.getNumChannels() <= 0)
            return;
        if (precision.load (std::memory_order_relaxed) != preparedPrecision)
            prepareEngine();                            // PRECISION was changed in the menu: the voice starts anew

        // the host's clock; without a host (or without a tempo from it) the sequencer runs at 120
        bool hostPlaying = false;
        double hostQuarters = 0.0, tempo = 120.0;
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
            {
                const auto quarters = position->getPpqPosition();
                const auto bpm = position->getBpm();
                hostPlaying = position->getIsPlaying() && quarters.hasValue();
                hostQuarters = quarters.orFallback (0.0);
                if (bpm.orFallback (0.0) > 1.0)
                    tempo = *bpm;
            }

        // the ARP tab's sequencer: with it on, the notes that came in are the tonic and its pattern is what plays
        sequencer.process (midi, numSamples, preparedRate, tempo, hostPlaying, hostQuarters);
        engine.setSettings (reader.settings());

        // the window's levers and AUTO
        const int moves = leverMoves.load (std::memory_order_relaxed);
        if (moves != seenLeverMoves)
        {
            seenLeverMoves = moves;
            engine.pitchWheel (bendLever.load (std::memory_order_relaxed));
            engine.modWheel (modLever.load (std::memory_order_relaxed));
        }
        const int presses = autoTunePresses.load (std::memory_order_relaxed);
        if (presses != seenAutoTune)
        {
            seenAutoTune = presses;
            engine.autoTune();
        }

        // the block in Vital's pieces, each key and wheel at its own sample
        if (right.getNumSamples() < numSamples)
            right.setSize (1, numSamples, false, false, true);
        float* outLeft = buffer.getWritePointer (0);
        float* outRight = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : right.getWritePointer (0);
        auto event = midi.cbegin();
        for (int start = 0; start < numSamples; start += Engine::kMaxBlock)
        {
            const int count = juce::jmin (Engine::kMaxBlock, numSamples - start);
            for (; event != midi.cend() && (*event).samplePosition < start + count; ++event)
                handle ((*event).getMessage(), juce::jmax (0, (*event).samplePosition - start));
            engine.render (outLeft + start, outRight + start, count);
        }
        for (; event != midi.cend(); ++event)
            handle ((*event).getMessage(), 0);

        if (buffer.getNumChannels() == 1)
        {
            // one channel: the MONO jack, the two buses together
            buffer.addFrom (0, 0, right, 0, 0, numSamples);
            buffer.applyGain (0, 0, numSamples, 0.5f);
        }
        for (int channel = 2; channel < buffer.getNumChannels(); ++channel)
            buffer.clear (channel, 0, numSamples);
        gateLight.store (engine.activeVoices() > 0, std::memory_order_relaxed);
        tuningLight.store (engine.tuning(), std::memory_order_relaxed);
        midi.clear();
    }

    juce::AudioProcessorEditor* PolarisProcessor::createEditor()
    {
        return new ui::PolarisEditor (*this);
    }

    // ---- the memory ----

    SoundValues PolarisProcessor::sound() const
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = reader.get (i);
        return values;
    }

    void PolarisProcessor::setSound (const SoundValues& values)
    {
        // HOLD and CHORD stay as the hands left them
        for (int i = 0; i < kNumSoundParams; ++i)
            if (storedInPreset (i))
                setParam (apvts, i, values[(size_t) i]);
    }

    Preset PolarisProcessor::panelSound() const
    {
        Preset preset;
        preset.name = soundName;
        preset.values = valuesOf (sound());
        preset.extra = arpForPreset (*sequencer.toXml());
        return preset;
    }

    void PolarisProcessor::putOnPanel (const Preset& preset)
    {
        setSound (soundOf (preset));
        soundName = preset.name;
        // the ARP tab whole, as the preset keeps it (a preset without it leaves the tab as it is)
        if (preset.extra.isNotEmpty())
            if (auto arp = juce::parseXML (preset.extra))
            {
                sequencer.fromXml (*arp);
                stateVersion.fetch_add (1);
            }
    }

    void PolarisProcessor::loadPreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        presetIndex = index;
        putOnPanel (store->get (index));
    }

    void PolarisProcessor::applySound (const Preset& preset)
    {
        // a sound from a file is no program of the memory: the panel plays it as it stands
        putOnPanel (preset);
        presetIndex = -1;
    }

    void PolarisProcessor::initSound()
    {
        putOnPanel (store->initPreset());
        presetIndex = -1;
    }

    void PolarisProcessor::storePreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        // the place keeps the category it is filed under: a bank is not split into more of them
        Preset preset = panelSound();
        preset.category = store->get (index).category;
        store->set (index, preset);
        presetIndex = index;
    }

    int PolarisProcessor::storeNewPreset (int bank)
    {
        // the new place joins the bank's last sounds under their category
        Preset preset = panelSound();
        if (juce::isPositiveAndBelow (bank, store->numBanks()) && store->bankSize (bank) > 0)
            preset.category = store->get (store->indexOf (bank, store->bankSize (bank) - 1)).category;
        presetIndex = store->add (bank, preset);
        return presetIndex;
    }

    void PolarisProcessor::say (const juce::String& text)
    {
        message = text;
        ++messages;
    }

    void PolarisProcessor::stepPreset (int delta)
    {
        const int count = store->size();
        if (count > 0)
            loadPreset (((presetIndex < 0 ? (delta > 0 ? -1 : 0) : presetIndex) + delta + count) % count);
    }

    void PolarisProcessor::savePreset (const juce::String& name)
    {
        const int bank = store->userBank();
        Preset preset = panelSound();
        preset.name = name.substring (0, store->format().nameLength);
        preset.category = PolarisMemory::kUserBank;
        int at = -1;
        for (int place = 0; place < store->bankSize (bank); ++place)
            if (store->get (store->indexOf (bank, place)).name == preset.name)
                at = store->indexOf (bank, place);
        if (at >= 0)
            store->set (at, preset);
        else
            at = store->add (bank, preset);
        presetIndex = at;
        soundName = preset.name;
    }

    // ---- the programmer ----

    PolarisProcessor::Slot PolarisProcessor::slot() const
    {
        Slot s;
        if (! juce::isPositiveAndBelow (presetIndex, store->size()))
        {
            s.group = chosenGroup;
            return s;
        }
        const auto where = store->where (presetIndex);
        s.bank = where.bank;
        s.page = where.place / 32;
        s.group = (where.place % 32) / 8;
        s.program = where.place % 8;
        return s;
    }

    void PolarisProcessor::chooseGroup (int group)
    {
        // the group of the page; its program of the same number when one is loaded, else the group waits for a number
        chosenGroup = juce::jlimit (0, 3, group);
        const Slot now = slot();
        if (now.bank >= 0 && now.program >= 0)
        {
            const int place = now.page * 32 + chosenGroup * 8 + now.program;
            if (place < store->bankSize (now.bank))
                loadPreset (store->indexOf (now.bank, place));
        }
    }

    void PolarisProcessor::chooseProgram (int program)
    {
        const Slot now = slot();
        const int bank = juce::jmax (0, now.bank);
        const int group = now.bank >= 0 ? now.group : chosenGroup;
        if (bank >= store->numBanks())
            return;
        const int place = now.page * 32 + group * 8 + juce::jlimit (0, 7, program);
        if (place < store->bankSize (bank))
            loadPreset (store->indexOf (bank, place));
    }

    void PolarisProcessor::writeProgram (int group, int program, const juce::String& name)
    {
        // a slot of the User bank (A1 ... D8 of its first page); the slots before it that are not there yet are
        // filled with the Init sound
        const int bank = store->userBank();
        const int slotNumber = juce::jlimit (0, 3, group) * 8 + juce::jlimit (0, 7, program);
        while (store->bankSize (bank) <= slotNumber)
        {
            const int empty = store->bankSize (bank);
            Preset plain = store->initPreset();
            plain.name = "Init " + juce::String::charToString ((juce::juce_wchar) ('A' + (empty % 32) / 8)) + juce::String (empty % 8 + 1);
            plain.category = PolarisMemory::kUserBank;
            store->add (bank, plain);
        }
        Preset preset = panelSound();
        preset.name = name.substring (0, store->format().nameLength);
        preset.category = PolarisMemory::kUserBank;
        presetIndex = store->indexOf (bank, slotNumber);
        store->set (presetIndex, preset);
        soundName = preset.name;
    }

    void PolarisProcessor::manual()
    {
        // the panel plays as it stands; no program is chosen
        if (const Slot now = slot(); now.group >= 0)
            chosenGroup = now.group;
        presetIndex = -1;
        soundName = "Manual";
    }

    // ---- the project ----

    void PolarisProcessor::getStateInformation (juce::MemoryBlock& destination)
    {
        const auto xml = apvts.copyState().createXml();
        if (xml == nullptr)
            return;
        xml->setAttribute ("presetName", soundName);
        xml->setAttribute ("presetIndex", presetIndex);
        // the place in use also by its bank and its number there: the row's own count moves as banks come and go
        if (juce::isPositiveAndBelow (presetIndex, store->size()))
        {
            const auto where = store->where (presetIndex);
            xml->setAttribute ("presetBank", store->bankName (where.bank));
            xml->setAttribute ("presetPlace", where.place);
        }
        xml->setAttribute ("precision", precision.load());
        xml->setAttribute (kLevelMark, line::kBusVoltsAtFullScale);
        xml->addChildElement (sequencer.toXml().release());
        copyXmlToBinary (*xml, destination);
    }

    void PolarisProcessor::setStateInformation (const void* data, int size)
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr)
            return;
        soundName = xml->getStringAttribute ("presetName", soundName);
        presetIndex = xml->getIntAttribute ("presetIndex", -1);
        if (presetIndex >= store->size())
            presetIndex = -1;
        const int bank = store->findBank (xml->getStringAttribute ("presetBank"));
        const int place = xml->getIntAttribute ("presetPlace", -1);
        if (bank >= 0 && juce::isPositiveAndBelow (place, store->bankSize (bank)))
            presetIndex = store->indexOf (bank, place);
        precision.store (juce::jlimit (0, 1, xml->getIntAttribute ("precision", 0)));
        if (auto* arpXml = xml->getChildByName (ArpSequencer::kXmlTag))
        {
            sequencer.fromXml (*arpXml);
            xml->removeChildElement (arpXml, true);
        }
        // a project saved before the output level was raised: its VOLUME is turned down by as much, so it sounds
        // as it was saved
        if (! xml->hasAttribute (kLevelMark))
            for (auto* param : xml->getChildWithTagNameIterator ("PARAM"))
                if (param->getStringAttribute ("id") == paramId (kVolume))
                    param->setAttribute ("value", (double) volumeFromBefore ((float) param->getDoubleAttribute ("value", 0.8)));
        xml->removeAttribute (kLevelMark);
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        stateVersion.fetch_add (1);
    }
}
