#include "presets.h"

#include "arpeggiator/arp_sequencer.h"

#include "PolarisBanks.h"

#include <map>

namespace polaris
{
    juce::File dataFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Polaris");
    }

    SoundValues plainSound()
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = info (i).initial;
        return values;
    }

    SoundValues soundOf (const Preset& preset)
    {
        SoundValues values = plainSound();
        for (size_t i = 0; i < values.size() && i < preset.values.size(); ++i)
            values[i] = preset.values[i];
        return values;
    }

    std::vector<float> valuesOf (const SoundValues& values)
    {
        return { values.begin(), values.end() };
    }

    juce::String arpForPreset (const juce::XmlElement& arp)
    {
        juce::XmlElement kept (arp);
        kept.removeAttribute ("enabled");
        kept.removeAttribute ("latch");
        return kept.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
    }

    presetmenu::Format memoryFormat()
    {
        presetmenu::Format format;
        format.product = "Polaris";
        format.bankExtension = ".polarisbank";
        format.presetExtension = ".polarispreset";
        format.initName = "Init";
        format.extraTag = arpeggiator::ArpSequencer::kXmlTag;
        for (int i = 0; i < kNumSoundParams; ++i)
            format.params.push_back ({ info (i).id, info (i).minimum, info (i).maximum, info (i).initial });
        return format;
    }

    namespace
    {
        // The factory banks the plugin carries (data/banks), in the order of their files' names
        std::vector<presetmenu::FactoryBank> carriedBanks (const presetmenu::Format& format)
        {
            std::map<juce::String, juce::String> files;
            for (int i = 0; i < polarisbanks::namedResourceListSize; ++i)
            {
                int size = 0;
                if (const char* data = polarisbanks::getNamedResource (polarisbanks::namedResourceList[i], size))
                    files[polarisbanks::originalFilenames[i]] = juce::String::fromUTF8 (data, size);
            }
            juce::StringArray names, texts;
            for (const auto& [name, text] : files)
            {
                names.add (name);
                texts.add (text);
            }
            return presetmenu::factoryBanksFrom (format, names, texts);
        }
    }

    PolarisMemory::PolarisMemory()
        : presetmenu::BankMemory (memoryFormat(), carriedBanks (memoryFormat()))
    {
    }

    int PolarisMemory::userBank()
    {
        const int found = findBank (kUserBank);
        return found >= 0 ? found : addBank (kUserBank);
    }
}
