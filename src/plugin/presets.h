// Polaris: the memory - the one of Code\Libraries\PresetMenu that the synths of the line share. A preset holds what
// makes the sound and what is played, so it can be handed to someone whole: every parameter but HOLD and CHORD
// (storedInPreset, parameters.h) and the ARP tab whole (<Arp> with its ON and LATCH); a preset without <Arp> leaves the
// ARP tab as it is. The factory bank (data/banks of the project) is carried inside the plugin and written to
// Documents\Polaris\Banks when its file is missing or comes from an older issue; the player's banks are the other
// files there, the User bank among them (WRITE stores there).
// A bank file:  <PolarisBank name="..." factory="..." edited="0"> <Preset name="..." category="...">
//               <p id="vcf_freq" v="0.62"/> ... <Arp .../> </Preset> ...
// Only values that differ from the Init sound are written.
#pragma once

#include "parameters.h"

#include "presetmenu/bank_memory.h"

namespace polaris
{
    using presetmenu::Preset;

    juce::File dataFolder();                // Documents\Polaris
    SoundValues plainSound();
    SoundValues soundOf (const Preset& preset);
    std::vector<float> valuesOf (const SoundValues& values);

    // An <Arp> element as a preset keeps it: whole, on one line of text
    juce::String arpForPreset (const juce::XmlElement& arp);

    // How Polaris keeps its memory: the parameters by their ids, the files' names, <Arp> beside the values
    presetmenu::Format memoryFormat();

    // One memory for every copy of the plugin (a juce::SharedResourcePointer); the window's thread only
    class PolarisMemory : public presetmenu::BankMemory
    {
    public:
        static constexpr const char* kUserBank = "User";

        PolarisMemory();

        // The User bank's number; made when there is none
        int userBank();
    };
}
