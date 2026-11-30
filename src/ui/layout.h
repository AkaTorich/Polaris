// Polaris: the panel as a list of parts. Everything the window shows over its still picture is a part: a knob, a
// button with its lamp, a slide switch, a lever, a lamp alone, the display. A part has a name, a kind, a place, and
// what it stands on (a parameter and the position it sets) or does (an action). The window is built from this list
// alone, and a skin may move, resize, redraw or hide any part by its name (skin.h), so any arrangement is possible.
// The built-in arrangement follows the instrument of 1979: a black case; over it, light grey plates - MANUAL,
// CONTROL and MODULATION the panel's whole height, OSCILLATORS, FILTER and ENVELOPES beside them with the long
// PROGRAMMER strip under those; the levers' panel at the lower left (the instrument has it beside its keyboard). Over
// it the black strip with the name, the display and the arrows that step through the presets (the instrument has no
// display).
// Places are in the panel's own units; the window scales them.
#pragma once

#include "plugin/parameters.h"

#include <juce_graphics/juce_graphics.h>

#include <vector>

namespace polaris::ui
{
    constexpr int kWidth = 1560, kHeight = 560;
    constexpr int kTabStrip = 24;                   // the strip over the panel that switches SYNTH, ARP, PRESETS
    constexpr float kSweepDegrees = 300.0f;         // a knob's turn from end to end

    using Place = juce::Rectangle<float>;

    // Knob: a parameter's knob; Lamp: a button with a lamp that sets its parameter to a position (and, when it
    // `toggles`, back to 0 when pressed lit); Slide: a switch of two or three positions; Lever: a lever (the pitch
    // lever springs back); Led: a lamp alone, lit by a parameter; Button: a button with an action (its lamp, when it
    // has one, lit by the window); Display
    enum class Kind { Knob, Lamp, Slide, Lever, Led, Button, Display };

    // What a button does
    enum Action
    {
        kNoAction, kPresetPrevious, kPresetNext,
        kAutoTune, kHold, kChord,
        kGroupA, kGroupB, kGroupC, kGroupD,
        kProgram1, kProgram2, kProgram3, kProgram4, kProgram5, kProgram6, kProgram7, kProgram8,
        kWrite, kManual, kCassetteSave, kCassetteLoad,
        kBendLever, kModLever
    };

    struct Part
    {
        juce::String id;                            // its name in skin.xml
        Kind kind = Kind::Button;
        Place place;
        int param = -1;                             // a knob, a lamp, a switch: the parameter
        int position = 1;                           // a lamp: the position it sets
        bool toggles = false;                       // a lamp: pressed lit, it sets 0
        int action = kNoAction;                     // a button, a lever
        bool lamp = false;                          // a button: it has a lamp
        juce::String label;                         // the built-in look's lettering over it
        int sign = 0;                               // a button's sign: -1 an arrow back, +1 an arrow on
    };

    const std::vector<Part>& parts();
    const Part* partFor (const juce::String& id);
    int positionsOf (const Part& part);             // a switch's positions

    // The built-in look's plates (the instrument's sections), each with its name and where the name stands, and the
    // words printed on them that belong to no single part
    struct Section
    {
        const char* title;
        Place box;
        bool titleOnTop = false;
    };
    const std::vector<Section>& sections();

    struct Caption
    {
        const char* text;
        float x, y;
        float size;
    };
    const std::vector<Caption>& captions();

    // The levers' plate, the black strip at the top, the mark at the lower right
    const Place kHeader (0.0f, 0.0f, (float) kWidth, 96.0f);
    const Place kLeverPlate (22.0f, 458.0f, 410.0f, 94.0f);
    const Place kMark (1250.0f, 470.0f, 288.0f, 70.0f);
}
