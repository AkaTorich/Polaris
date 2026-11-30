// Polaris: how the window is drawn. The built-in look is drawn here after the instrument of 1979: a black case, light
// grey plates with rounded corners and black lettering for its sections, black knobs with a white line, black square
// buttons with a red lamp in them, the levers' dark plate with its slide switches, the name in outlined slanted
// letters in the black strip at the top. When a skin is set, its pictures and places are used instead, part by part
// (skin.h). The panel without its moving parts is one still picture; the moving parts are drawn over pieces of it.
#pragma once

#include "skin.h"

namespace polaris::ui
{
    class Art
    {
    public:
        Art();

        void setSkin (const Skin* skin)             { current = skin; }
        const Skin* skin() const                    { return current; }

        juce::Font panelFont (float height) const;      // the lettering
        juce::Font displayFont (float height) const;    // the display's segment letters

        // The panel's size and a part's place on it, in units: the skin's, or the built-in look's
        float width() const                         { return current != nullptr ? current->width : (float) kWidth; }
        float height() const                        { return current != nullptr ? current->height : (float) kHeight; }
        Place place (const Part& part) const;
        bool hidden (const Part& part) const;
        float sweep (const Part& part) const;

        // The panel without its moving parts, `pixels` to a unit
        juce::Image backdrop (float pixels) const;

        // The moving parts, drawn into `bounds` (in the graphics' own coordinates)
        void drawKnob (juce::Graphics&, Place bounds, const Part&, float position) const;       // position 0 ... 1
        void drawSlide (juce::Graphics&, Place bounds, const Part&, int position) const;
        void drawButton (juce::Graphics&, Place bounds, const Part&, bool down, bool lit) const;
        void drawLed (juce::Graphics&, Place bounds, const Part&, bool lit) const;
        void drawLever (juce::Graphics&, Place bounds, const Part&, float position) const;      // 0 bottom ... 1 top
        void drawDisplay (juce::Graphics&, Place bounds, const Part&, const juce::String& upper, const juce::String& lower) const;

        // The button's cap without its lamp lit, and the lamp alone, as the skin template draws them
        void drawCap (juce::Graphics&, Place bounds, bool down) const;
        void drawLamp (juce::Graphics&, Place bounds, bool lit) const;

    private:
        void drawPlate (juce::Graphics&) const;         // in units

        const Skin* current = nullptr;
        juce::Typeface::Ptr panelFace, displayFace;
    };

    // Where a button's lamp sits in it: the upper middle of the cap
    Place lampPlace (Place button);
}
