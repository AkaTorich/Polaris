#include "plugin_editor.h"

#include "tab_look.h"

#include "skinlib/skin_file.h"

namespace polaris::ui
{
    namespace
    {
        constexpr int kTimerHz = 15;
        constexpr int kTouchedTicks = 22;               // how long the display shows a moved control: 1.5 s
        constexpr int kMessageTicks = 30;               // how long the strip shows a message of the PRESETS tab: 2 s
        constexpr int kSkinCheckTicks = 30;             // the skin's folder is looked at every 2 s
        constexpr float kMinScale = 0.5f, kMaxScale = 1.6f;
        const char* const kTabNames[] = { "SYNTH", "ARP", "PRESETS" };

        // the menu's items
        enum
        {
            kSavePreset = 1, kExportSkin, kPrecisionNormal, kPrecisionHigh, kBuiltInSkin = 10, kFirstSkin = 11,
            kFirstSwitch = 200, kFirstPan = 400, kFirstPreset = 1000
        };
        // the switches the menu sets: the voice cards fitted, how far they differ
        const int kMenuSwitches[] = { kVoices, kSpread };
        // a card's PAN in the menu: from the left through the middle to the right
        const float kPanSteps[] = { 0.0f, 0.1f, 0.2f, 0.35f, 0.5f, 0.65f, 0.8f, 0.9f, 1.0f };

        juce::File settingsFile()
        {
            return dataFolder().getChildFile ("settings.xml");
        }
    }

    std::atomic<int> PolarisEditor::windowPaints { 0 }, PolarisEditor::partPaints { 0 }, PolarisEditor::backdropsMade { 0 },
                     PolarisEditor::skinsRead { 0 };

    PolarisEditor::PolarisEditor (PolarisProcessor& p)
        : juce::AudioProcessorEditor (p), processor (p)
    {
        setOpaque (true);
        for (const auto& part : parts())
        {
            PartComponent* made = nullptr;
            switch (part.kind)
            {
                case Kind::Knob:
                case Kind::Lamp:
                case Kind::Slide:
                case Kind::Led:
                    paramControls.push_back (std::make_unique<ParamControl> (*this, processor.state(), part));
                    made = paramControls.back().get();
                    break;
                case Kind::Button:
                {
                    buttons.push_back (std::make_unique<PushButton> (*this, part));
                    auto* button = buttons.back().get();
                    const int action = part.action;
                    button->onClick = [this, action] { pressed (action); };
                    if (part.lamp)
                        button->litWhen = [this, action] { return lampOf (action); };
                    made = button;
                    break;
                }
                case Kind::Lever:
                {
                    levers.push_back (std::make_unique<Lever> (*this, part));
                    auto* lever = levers.back().get();
                    auto& value = part.action == kBendLever ? processor.bendLever : processor.modLever;
                    lever->value = [&value] { return value.load (std::memory_order_relaxed); };
                    lever->setValue = [this, &value] (float v)
                    {
                        value.store (v, std::memory_order_relaxed);
                        processor.leverMoves.fetch_add (1);
                    };
                    made = lever;
                    break;
                }
                case Kind::Display:
                    display = std::make_unique<Display> (*this, part);
                    display->onClick = [this]
                    {
                        const juce::Component::SafePointer<PolarisEditor> safe (this);
                        // drawn inside the plugin's own window, as in the rest of the line: a menu in a window of
                        // its own flickers in a host
                        memoryMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (display.get()).withParentComponent (this),
                                                    [safe] (int item)
                                                    {
                                                        if (safe != nullptr && item != 0)
                                                            safe->menuChosen (item);
                                                    });
                    };
                    made = display.get();
                    break;
            }
            if (made != nullptr)
            {
                addAndMakeVisible (*made);
                all.push_back (made);
            }
        }

        // the ARP and PRESETS tabs, the libraries' own, in the panel's lettering and the case's colours
        const auto font = [this] (float height) { return panelArt.panelFont (height); };
        arpeggiator::Host arpHost;
        arpHost.sequencer = &processor.arp();
        arpHost.dataFolder = dataFolder();
        arpHost.extension = ".polarisarp";
        arpHost.colours = tab::arpColours();
        arpHost.font = font;
        arp = std::make_unique<arpeggiator::ArpPage> (arpHost);
        addChildComponent (*arp);
        presets = std::make_unique<presetmenu::PresetPage> (processor, presetmenu::Look { tab::presetColours(), font });
        presets->onLoaded = [this] { timerCallback(); };
        addChildComponent (*presets);
        seenMessages = processor.messages;

        setResizable (true, true);
        if (processor.editorWidth.load() > 0)           // opened again: the size it had
            setSize (processor.editorWidth.load(), 10);
        else
            setSize (juce::roundToInt ((float) kWidth * 0.8f), 10);
        chooseSkin (savedSkin());
        showTab (juce::jlimit (0, (int) kNumTabs - 1, processor.shownTab.load()));
        timerCallback();                                // everything shows its value from the first picture on
        startTimerHz (kTimerHz);
    }

    PolarisEditor::~PolarisEditor()
    {
        stopTimer();
    }

    // ---- the look ----

    juce::String PolarisEditor::savedSkin()
    {
        if (const auto xml = juce::parseXML (settingsFile()))
            return xml->getStringAttribute ("skin");
        return {};
    }

    void PolarisEditor::rememberSkin (const juce::String& name)
    {
        juce::XmlElement xml ("Polaris");
        xml.setAttribute ("skin", name);
        settingsFile().getParentDirectory().createDirectory();
        xml.writeTo (settingsFile());
    }

    void PolarisEditor::chooseSkin (const juce::String& name)
    {
        std::unique_ptr<Skin> loaded;
        if (name.isNotEmpty())
        {
            loaded = Skin::load (Skin::skinsFolder().getChildFile (name));
            ++skinsRead;
        }
        panelArt.setSkin (loaded.get());
        skin = std::move (loaded);
        skinStamp = skin != nullptr ? Skin::stampOf (skin->folder) : 0;
        backdrop = {};

        // the window keeps the panel's proportions, whatever the skin's units are
        const float w = panelArt.width(), h = panelArt.height() + (float) kTabStrip;
        const float now = getWidth() > 0 ? (float) getWidth() / w : 0.8f;
        if (auto* limits = getConstrainer())
        {
            limits->setFixedAspectRatio ((double) w / (double) h);
            limits->setSizeLimits (juce::roundToInt (w * kMinScale), juce::roundToInt (h * kMinScale),
                                   juce::roundToInt (w * kMaxScale), juce::roundToInt (h * kMaxScale));
        }
        setSize (juce::roundToInt (w * now), juce::roundToInt (h * now));
        resized();
        showTab (tab);                                  // a skin may hide parts
        repaint();
    }

    juce::File PolarisEditor::exportSkinTemplate()
    {
        // a new folder every time: what is being drawn in an older one is never written over
        const auto folder = skinlib::newTemplateFolder (dataFolder());
        return exportSkin (folder) ? folder : juce::File();
    }

    void PolarisEditor::makeBackdrop()
    {
        // drawn in the screen's own pixels, so it stays sharp on a scaled display
        const float pixels = scale * (float) juce::Component::getApproximateScaleFactorForComponent (this);
        if (backdrop.isValid() && pixels == backdropScale)
            return;
        backdropScale = pixels;
        backdrop = panelArt.backdrop (pixels);
        ++backdropsMade;
    }

    void PolarisEditor::paintBehind (juce::Graphics& g, juce::Component& component)
    {
        makeBackdrop();
        ++partPaints;
        const auto area = component.getBounds() - origin;
        const float ratio = backdropScale / scale;
        g.setOpacity (1.0f);                            // a picture is drawn as strongly as the last colour set
        g.drawImage (backdrop, 0, 0, component.getWidth(), component.getHeight(),
                     juce::roundToInt ((float) area.getX() * ratio), juce::roundToInt ((float) area.getY() * ratio),
                     juce::roundToInt ((float) area.getWidth() * ratio), juce::roundToInt ((float) area.getHeight() * ratio));
    }

    // ---- the window ----

    juce::Rectangle<int> PolarisEditor::tabBounds (int index) const
    {
        const int width = juce::roundToInt (96.0f * scale);
        return { juce::roundToInt (10.0f * scale) + index * width, 0, width, origin.y };
    }

    juce::Rectangle<int> PolarisEditor::messageBounds() const
    {
        const int left = tabBounds (kNumTabs - 1).getRight() + juce::roundToInt (20.0f * scale);
        return { left, 0, juce::jmax (0, getWidth() - left - juce::roundToInt (14.0f * scale)), origin.y };
    }

    void PolarisEditor::paint (juce::Graphics& g)
    {
        ++windowPaints;
        // the strip of tabs
        g.setColour (tab::kStrip);
        g.fillRect (0, 0, getWidth(), origin.y);
        g.setFont (panelArt.panelFont (12.0f * scale).withExtraKerningFactor (0.12f));
        for (int i = 0; i < kNumTabs; ++i)
        {
            const auto area = tabBounds (i);
            if (i == tab)
            {
                g.setColour (tab::kPlate);
                g.fillRect (area.withTrimmedTop (juce::roundToInt (3.0f * scale)));
                g.setColour (tab::kActive);
                g.fillRect (area.withHeight (juce::roundToInt (3.0f * scale)));
            }
            g.setColour (i == tab ? tab::kText : tab::kValue.withAlpha (0.6f));
            g.drawText (kTabNames[i], area, juce::Justification::centred, false);
        }
        if (messageTicks > 0)
        {
            g.setColour (tab::kActive);
            g.drawText (processor.message.toUpperCase(), messageBounds(), juce::Justification::centredRight, true);
        }

        if (tab == kSynthTab)
        {
            makeBackdrop();
            g.setOpacity (1.0f);
            g.drawImage (backdrop, juce::Rectangle<float> ((float) origin.x, (float) origin.y,
                                                           panelArt.width() * scale, panelArt.height() * scale));
        }
    }

    void PolarisEditor::resized()
    {
        scale = (float) getWidth() / panelArt.width();
        origin = { 0, juce::roundToInt ((float) kTabStrip * scale) };
        for (auto* component : all)
        {
            const Place at = panelArt.place (component->part());
            component->setBounds (juce::Rectangle<float> (at.getX() * scale, at.getY() * scale, at.getWidth() * scale, at.getHeight() * scale)
                                      .translated ((float) origin.x, (float) origin.y).toNearestInt());
        }
        if (arp != nullptr)
            arp->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        if (presets != nullptr)
            presets->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        processor.editorWidth.store (getWidth());
    }

    void PolarisEditor::showTab (int index)
    {
        tab = juce::jlimit (0, (int) kNumTabs - 1, index);
        processor.shownTab.store (tab);
        const bool synth = tab == kSynthTab;
        for (auto* component : all)
            component->setVisible (synth && ! panelArt.hidden (component->part()));
        if (arp != nullptr)
            arp->setVisible (tab == kArpTab);
        if (presets != nullptr)
        {
            if (tab == kPresetTab)
                presets->refresh();
            presets->setVisible (tab == kPresetTab);
        }
        repaint();
    }

    void PolarisEditor::mouseDown (const juce::MouseEvent& e)
    {
        for (int i = 0; i < kNumTabs; ++i)
            if (tabBounds (i).contains (e.getPosition()))
                showTab (i);
    }

    void PolarisEditor::touched (int param)
    {
        touchedParam = param;
        touchedTicks = kTouchedTicks;
    }

    float PolarisEditor::valueOf (int param) const
    {
        return processor.state().getRawParameterValue (paramId (param))->load();
    }

    // ---- the buttons ----

    int PolarisEditor::lampOf (int action) const
    {
        const auto slot = processor.slot();
        switch (action)
        {
            case kAutoTune: return processor.tuningLight.load (std::memory_order_relaxed) ? 1 : 0;
            case kHold:     return valueOf (kHold) > 0.5f ? 1 : 0;
            case kChord:    return valueOf (kChord) > 0.5f ? 1 : 0;
            case kWrite:    return writing ? 2 : 0;
            case kManual:   return processor.presetIndex < 0 ? 1 : 0;
            default:        break;
        }
        if (action >= kGroupA && action <= kGroupD)
            return (writing ? writeGroup : slot.group) == action - kGroupA ? 1 : 0;
        if (action >= kProgram1 && action <= kProgram8)
            return ! writing && slot.program == action - kProgram1 ? 1 : 0;
        return 0;
    }

    void PolarisEditor::pressed (int action)
    {
        auto& state = processor.state();
        switch (action)
        {
            case kPresetPrevious:
            case kPresetNext:
                processor.stepPreset (action == kPresetPrevious ? -1 : 1);
                break;
            case kAutoTune:
                processor.autoTunePresses.fetch_add (1);
                break;
            case kHold:
                // HOLD in CHORD's time leaves CHORD (owner's manual); else it holds or lets go
                if (valueOf (kChord) > 0.5f)
                    setParam (state, kChord, 0.0f);
                else
                    setParam (state, kHold, valueOf (kHold) > 0.5f ? 0.0f : 1.0f);
                break;
            case kChord:
                // CHORD keeps what HOLD holds and plays it from one key; HOLD is then let go
                if (valueOf (kChord) > 0.5f)
                    setParam (state, kChord, 0.0f);
                else
                {
                    setParam (state, kChord, 1.0f);
                    setParam (state, kHold, 0.0f);
                }
                break;
            case kWrite:
                writing = ! writing;
                writeGroup = juce::jmax (0, processor.slot().group);
                break;
            case kManual:
                writing = false;
                processor.manual();
                break;
            case kCassetteSave:
                saveCassette();
                break;
            case kCassetteLoad:
                loadCassette();
                break;
            default:
                break;
        }
        if (action >= kGroupA && action <= kGroupD)
        {
            if (writing)
                writeGroup = action - kGroupA;
            else
                processor.chooseGroup (action - kGroupA);
        }
        else if (action >= kProgram1 && action <= kProgram8)
        {
            const int program = action - kProgram1;
            if (writing)
            {
                writing = false;
                const int group = writeGroup;
                const juce::String slotName = juce::String::charToString ((juce::juce_wchar) ('A' + group)) + juce::String (program + 1);
                const juce::Component::SafePointer<PolarisEditor> safe (this);
                askName ("Write " + slotName, processor.soundName, [safe, group, program] (const juce::String& name)
                {
                    if (safe != nullptr)
                        safe->processor.writeProgram (group, program, name);
                });
            }
            else
                processor.chooseProgram (program);
        }
        timerCallback();
    }

    void PolarisEditor::saveCassette()
    {
        // the bank of the program that sounds (or the User bank) as a file of its own
        auto& memory = processor.memory();
        const auto slot = processor.slot();
        const int bank = slot.bank >= 0 ? slot.bank : memory.findBank (PolarisMemory::kUserBank);
        if (bank < 0)
        {
            processor.say ("No User bank yet");
            return;
        }
        const auto extension = memory.format().bankExtension;
        chooser = std::make_unique<juce::FileChooser> ("Save the bank", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                                             .getChildFile (juce::File::createLegalFileName (memory.bankName (bank)) + extension),
                                                       "*" + extension);
        const juce::Component::SafePointer<PolarisEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe, bank, extension] (const juce::FileChooser& c)
                              {
                                  const auto target = c.getResult();
                                  if (safe == nullptr || target == juce::File())
                                      return;
                                  auto& bankMemory = safe->processor.memory();
                                  const bool ok = bank < bankMemory.numBanks() && bankMemory.exportBank (bank, target.withFileExtension (extension));
                                  safe->processor.say (ok ? "Bank saved" : "Cannot write the bank");
                              });
    }

    void PolarisEditor::loadCassette()
    {
        // a bank file joins the banks in Documents\Polaris\Banks (a name that is there gets a number)
        const auto extension = processor.memory().format().bankExtension;
        chooser = std::make_unique<juce::FileChooser> ("Load a bank", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                       "*" + extension);
        const juce::Component::SafePointer<PolarisEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& c)
                              {
                                  const auto source = c.getResult();
                                  if (safe == nullptr || ! source.existsAsFile())
                                      return;
                                  const int made = safe->processor.memory().importBank (source);
                                  safe->processor.say (made >= 0 ? "Bank loaded" : "Not a bank");
                                  if (safe->presets != nullptr)
                                      safe->presets->refresh();
                              });
    }

    void PolarisEditor::timerCallback()
    {
        ++ticks;
        const int state = processor.stateVersion.load();
        if (state != seenState)
        {
            seenState = state;
            arp->loadFromSequencer();
        }

        if (tab == kSynthTab)
        {
            for (auto& control : paramControls)
                control->sync();
            const bool blink = (ticks / 4) % 2 == 0;
            for (auto& button : buttons)
                button->sync (blink);
            for (auto& lever : levers)
                lever->sync();
            if (display != nullptr)
            {
                if (writing)
                    display->setLines ("WRITE", "GROUP " + juce::String::charToString ((juce::juce_wchar) ('A' + writeGroup)) + " - PROGRAM ?");
                else if (touchedTicks > 0 && touchedParam >= 0)
                {
                    --touchedTicks;
                    display->setLines (info (touchedParam).shown, valueText (touchedParam, valueOf (touchedParam)));
                }
                else if (processor.tuningLight.load (std::memory_order_relaxed))
                    display->setLines ("AUTO", "TUNING");
                else
                {
                    const auto slot = processor.slot();
                    const juce::String where = slot.group >= 0 && slot.program >= 0
                        ? juce::String::charToString ((juce::juce_wchar) ('A' + slot.group)) + juce::String (slot.program + 1) + "  " : juce::String();
                    display->setLines (where + processor.soundName, processor.gateLight.load (std::memory_order_relaxed) ? "PLAYING" : "");
                }
            }
        }

        // a message of the PRESETS tab (or of the cassette): on the strip's right end for two seconds
        if (processor.messages != seenMessages)
        {
            seenMessages = processor.messages;
            messageTicks = kMessageTicks;
            repaint (messageBounds());
        }
        else if (messageTicks > 0 && --messageTicks == 0)
            repaint (messageBounds());

        // the PRESETS tab marks the sound on the panel, however it was loaded
        if (processor.presetIndex != seenPreset)
        {
            seenPreset = processor.presetIndex;
            if (tab == kPresetTab)
                presets->repaint();
        }

        // a skin being drawn: a picture written into its folder shows at once
        if (skin != nullptr && ticks % kSkinCheckTicks == 0 && Skin::stampOf (skin->folder) != skinStamp)
            chooseSkin (skin->folder.getFileName());
    }

    // ---- the menu ----

    juce::PopupMenu PolarisEditor::memoryMenu()
    {
        auto& memory = processor.memory();

        juce::PopupMenu menu, presetsMenu, cards, pans, skins;
        for (int bank = 0; bank < memory.numBanks(); ++bank)
        {
            // a bank's presets, under its categories when it files them under several
            juce::PopupMenu bankMenu;
            const auto categories = memory.categories (bank);
            auto addPlaces = [&] (juce::PopupMenu& to, int first, int count)
            {
                for (int place = first; place < first + count; ++place)
                {
                    const int index = memory.indexOf (bank, place);
                    to.addItem (kFirstPreset + index, memory.get (index).name, true, index == processor.presetIndex);
                }
            };
            if (categories.empty())
                addPlaces (bankMenu, 0, memory.bankSize (bank));
            for (const auto& category : categories)
            {
                juce::PopupMenu places;
                addPlaces (places, category.first, category.count);
                bankMenu.addSubMenu (category.title.isNotEmpty() ? category.title : memory.bankName (bank), places);
            }
            presetsMenu.addSubMenu (memory.bankName (bank), bankMenu);
        }
        menu.addSubMenu ("Presets", presetsMenu);
        menu.addItem (kSavePreset, "Save Preset As...");
        menu.addSeparator();

        // the voice cards: how many are fitted, how far they differ, where each one stands between the buses
        for (int which = 0; which < (int) std::size (kMenuSwitches); ++which)
        {
            const int param = kMenuSwitches[which];
            const auto names = choicesOf (param);
            const int now = juce::roundToInt (valueOf (param));
            juce::PopupMenu positions;
            for (int p = 0; p < names.size(); ++p)
                positions.addItem (kFirstSwitch + which * 10 + p, names[p], true, p == now);
            cards.addSubMenu (info (param).shown, positions);
        }
        for (int card = 0; card < kMaxCards; ++card)
        {
            const int param = kPan1 + card;
            const float now = valueOf (param);
            juce::PopupMenu steps;
            for (int s = 0; s < (int) std::size (kPanSteps); ++s)
                steps.addItem (kFirstPan + card * 16 + s, valueText (param, kPanSteps[s]), true, std::abs (now - kPanSteps[s]) < 0.02f);
            pans.addSubMenu ("Voice " + juce::String (card + 1) + "   " + valueText (param, now), steps);
        }
        cards.addSubMenu ("Pan", pans);
        menu.addSubMenu ("Voice Cards", cards);
        menu.addSeparator();

        const auto names = Skin::available();
        skins.addItem (kBuiltInSkin, "Built-in", true, skin == nullptr);
        for (int i = 0; i < names.size(); ++i)
            skins.addItem (kFirstSkin + i, names[i], true, skin != nullptr && skin->folder.getFileName() == names[i]);
        menu.addSubMenu ("Skin", skins);
        menu.addItem (kExportSkin, "Export Skin");

        // how finely the voices are stepped: the same circuit either way, High costs twice the work
        juce::PopupMenu precision;
        precision.addItem (kPrecisionNormal, "Normal", true, processor.precision.load() == 0);
        precision.addItem (kPrecisionHigh, "High", true, processor.precision.load() != 0);
        menu.addSubMenu ("Precision", precision);
        return menu;
    }

    void PolarisEditor::askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
    {
        auto* window = new juce::AlertWindow (title, {}, juce::MessageBoxIconType::NoIcon, this);
        window->addTextEditor ("name", initial);
        window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        const juce::Component::SafePointer<juce::AlertWindow> safe (window);
        window->enterModalState (true, juce::ModalCallbackFunction::create (
            [safe, done] (int result)
            {
                if (result == 1 && safe != nullptr)
                {
                    const auto name = safe->getTextEditorContents ("name").trim();
                    if (name.isNotEmpty())
                        done (name);
                }
            }), true);
    }

    void PolarisEditor::menuChosen (int item)
    {
        const juce::Component::SafePointer<PolarisEditor> safe (this);
        if (item >= kFirstPreset)
            processor.loadPreset (item - kFirstPreset);
        else if (item >= kFirstPan)
        {
            const int card = (item - kFirstPan) / 16, step = (item - kFirstPan) % 16;
            if (card < kMaxCards && step < (int) std::size (kPanSteps))
                setParam (processor.state(), kPan1 + card, kPanSteps[step]);
        }
        else if (item >= kFirstSwitch)
        {
            const int which = (item - kFirstSwitch) / 10;
            if (which < (int) std::size (kMenuSwitches))
                setParam (processor.state(), kMenuSwitches[which], (float) ((item - kFirstSwitch) % 10));
        }
        else if (item >= kFirstSkin)
        {
            const auto names = Skin::available();
            if (item - kFirstSkin < names.size())
            {
                rememberSkin (names[item - kFirstSkin]);
                chooseSkin (names[item - kFirstSkin]);
            }
        }
        else if (item == kBuiltInSkin)
        {
            rememberSkin ({});
            chooseSkin ({});
        }
        else if (item == kSavePreset)
            askName ("Save Preset", processor.soundName, [safe] (const juce::String& name)
            {
                if (safe != nullptr)
                {
                    safe->processor.savePreset (name);
                    safe->processor.say ("Saved to User");
                }
            });
        else if (item == kPrecisionNormal || item == kPrecisionHigh)
            processor.precision.store (item == kPrecisionHigh ? 1 : 0);
        else if (item == kExportSkin)
        {
            const auto folder = exportSkinTemplate();
            if (folder != juce::File())
                folder.revealToUser();
        }
    }
}
