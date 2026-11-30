// Polaris: the window. A strip over the panel switches three tabs: SYNTH (the panel), ARP (the arpeggiator with the
// Melody Atoms generators and a piano roll, Code\Libraries\Arpeggiator) and PRESETS (the memory,
// Code\Libraries\PresetMenu); the strip's right end shows the PRESETS tab's messages. The panel is built from the list of parts
// (layout.h): one component a part, placed where the built-in look or the skin puts it. The panel without its moving
// parts is one still picture, drawn once for the window's size; fifteen times a second the timer lets every part
// compare what it shows with what it should show, and only what changed is painted again.
// The buttons do what the instrument's do: AUTO tunes, HOLD keeps notes, CHORD keeps a chord to play from one key;
// the PROGRAMMER's GROUP and PROGRAM choose among the 32 programs of a bank's page, WRITE (then a GROUP and a PROGRAM)
// stores the sound in the User bank, MANUAL leaves the programs, CASSETTE saves and loads a bank as a file.
// A click on the display opens the menu: presets, the voice cards (how many, how far they differ, each one's PAN),
// the skin, the precision.
#pragma once

#include "controls.h"
#include "plugin/plugin_processor.h"

#include "arpeggiator/arp_page.h"
#include "presetmenu/preset_page.h"

namespace polaris::ui
{
    class PolarisEditor : public juce::AudioProcessorEditor,
                          public Panel,
                          private juce::Timer
    {
    public:
        explicit PolarisEditor (PolarisProcessor&);
        ~PolarisEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;

        // Panel
        void paintBehind (juce::Graphics&, juce::Component&) override;
        const Art& art() const override                 { return panelArt; }
        void touched (int param) override;

        // For the checks
        void showTab (int tab);
        void chooseSkin (const juce::String& name);     // empty: the built-in look
        juce::File exportSkinTemplate();
        juce::PopupMenu memoryMenu();
        arpeggiator::ArpPage& arpPage()                 { return *arp; }
        presetmenu::PresetPage& presetPage()            { return *presets; }
        // what the window has drawn so far: whole-window paints, parts painted, still pictures made, skins read
        static std::atomic<int> windowPaints, partPaints, backdropsMade, skinsRead;

    private:
        enum { kSynthTab, kArpTab, kPresetTab, kNumTabs };

        void timerCallback() override;
        void makeBackdrop();
        juce::Rectangle<int> tabBounds (int tab) const;
        juce::Rectangle<int> messageBounds() const;     // the strip's right end
        void menuChosen (int item);
        void pressed (int action);
        int lampOf (int action) const;                  // 0 dark, 1 lit, 2 blinking
        float valueOf (int param) const;
        void askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done);
        void saveCassette();
        void loadCassette();
        static juce::String savedSkin();
        static void rememberSkin (const juce::String& name);

        PolarisProcessor& processor;
        Art panelArt;
        std::unique_ptr<Skin> skin;
        juce::int64 skinStamp = 0;

        juce::Image backdrop;
        float backdropScale = 0.0f, scale = 1.0f;
        juce::Point<int> origin;                        // the panel's corner in the window: under the tab strip

        // the parts, each kind in its own list; `all` holds every one of them in the order of the list of parts
        std::vector<std::unique_ptr<ParamControl>> paramControls;
        std::vector<std::unique_ptr<PushButton>> buttons;
        std::vector<std::unique_ptr<Lever>> levers;
        std::unique_ptr<Display> display;
        std::vector<PartComponent*> all;
        std::unique_ptr<arpeggiator::ArpPage> arp;
        std::unique_ptr<presetmenu::PresetPage> presets;
        std::unique_ptr<juce::FileChooser> chooser;

        // WRITE: waiting for the GROUP and PROGRAM to write into
        bool writing = false;
        int writeGroup = 0;

        int tab = kSynthTab, ticks = 0, touchedParam = -1, touchedTicks = 0, seenState = -1, seenPreset = -2;
        int seenMessages = 0, messageTicks = 0;         // the PRESETS tab's message: shown for two seconds

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolarisEditor)
    };
}
