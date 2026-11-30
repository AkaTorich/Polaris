// Polaris: the plugin. Notes come in from the host; the ARP tab's sequencer may stand in front (a held key becomes its
// tonic). The keys, the wheels and the sustain pedal go to the engine at their sample; the window's levers stand in
// for the wheels; LEFT and RIGHT go out on the two channels (their sum on a mono one). The memory is the instrument's
// programmer: the 32 programs of a bank's page as GROUP A ... D and PROGRAM 1 ... 8, WRITE into the User bank; the
// PRESETS tab (Code\Libraries\PresetMenu) shows all of it.
#pragma once

#include "engine/engine.h"
#include "parameters.h"
#include "presets.h"

#include "arpeggiator/arp_sequencer.h"
#include "presetmenu/preset_host.h"

namespace polaris
{
    using arpeggiator::ArpSequencer;

    class PolarisProcessor : public juce::AudioProcessor,
                             public presetmenu::Host,
                             private presetmenu::BankMemory::Listener
    {
    public:
        PolarisProcessor();
        ~PolarisProcessor() override;

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override                         { return true; }
        const juce::String getName() const override             { return "Polaris"; }
        bool acceptsMidi() const override                       { return true; }
        bool producesMidi() const override                      { return false; }
        double getTailLengthSeconds() const override            { return 0.0; }
        int getNumPrograms() override                           { return 1; }
        int getCurrentProgram() override                        { return 0; }
        void setCurrentProgram (int) override                   {}
        const juce::String getProgramName (int) override        { return soundName; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& state()             { return apvts; }
        ArpSequencer& arp()                                     { return sequencer; }

        // Message thread: the memory. The place in use in the row of all banks (-1: none, MANUAL); a preset onto the
        // panel, the panel into a place, a sound from a file, the plain sound (presetmenu::Host: the PRESETS tab)
        PolarisMemory& memory() override                        { return *store; }
        int presetNumber() const override                       { return presetIndex; }
        juce::String presetName() const override                { return soundName; }
        void loadPreset (int index) override;
        void storePreset (int index) override;
        int storeNewPreset (int bank) override;
        Preset panelSound() const override;
        void applySound (const Preset& sound) override;
        void initSound() override;
        void say (const juce::String& text) override;

        SoundValues sound() const;
        void setSound (const SoundValues& values);
        void stepPreset (int delta);
        // Save Preset As... in the display's menu: into the User bank (a preset of that name there is replaced)
        void savePreset (const juce::String& name);

        // Message thread: the programmer. The program that sounds as its bank's page, group and number (-1: none,
        // MANUAL); choosing a group or a number loads that program of the page; writing stores the sound in the
        // User bank at the slot the group and number give
        struct Slot { int bank = -1, page = 0, group = -1, program = -1; };
        Slot slot() const;
        void chooseGroup (int group);
        void chooseProgram (int program);
        void writeProgram (int group, int program, const juce::String& name);
        void manual();

        juce::String soundName { "Init" };                  // the name of the sound on the panel
        int presetIndex = -1;
        int chosenGroup = 0;                                // the GROUP lit while no program of it is loaded
        // A short message of the PRESETS tab ("Bank saved") and a count raised with each one: the window shows it
        juce::String message;
        int messages = 0;
        // Counts up whenever a project or a saved arp was loaded: the window then reads everything anew
        std::atomic<int> stateVersion { 0 };

        // The window's levers: the values to draw (the wheels from the host move them as well) and a count the window
        // raises when its hand moved them; AUTO pressed in the window
        std::atomic<float> bendLever { 0.0f }, modLever { 0.0f };
        std::atomic<int> leverMoves { 0 }, autoTunePresses { 0 };

        // For the window
        std::atomic<bool> gateLight { false };              // a voice sounds
        std::atomic<bool> tuningLight { false };            // AUTO is tuning
        std::atomic<int> shownTab { 0 };
        // PRECISION in the display's menu: 0 normal, 1 high (the voice stepped twice as finely)
        std::atomic<int> precision { 0 };
        std::atomic<int> editorWidth { 0 };                 // the window's width when it was last open

        // For the checks: the engine itself
        Engine& engineForTests()                                { return engine; }

    private:
        static BusesProperties buses();
        void prepareEngine();
        void handle (const juce::MidiMessage& message, int sample);
        void putOnPanel (const Preset& preset);
        void placesMoved (int at, int by) override;         // presets were added or taken out before the place in use

        juce::AudioProcessorValueTreeState apvts;
        ParamReader reader;
        Engine engine;
        ArpSequencer sequencer;
        juce::SharedResourcePointer<PolarisMemory> store;
        juce::AudioBuffer<float> right;
        int preparedPrecision = 0, seenLeverMoves = 0, seenAutoTune = 0;
        double preparedRate = 48000.0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolarisProcessor)
    };
}
