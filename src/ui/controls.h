// Polaris: the panel's moving parts. Each one is a part of the list in layout.h and a component of its own; it is
// opaque: it paints its own piece of the panel's still picture and its moving part over it, and repaints only when
// what it shows changed. A control follows its parameter when the window's timer asks (sync, 15 times a second), so
// an automated knob does not wake the window more often than that.
#pragma once

#include "art.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

namespace polaris::ui
{
    // What the parts need from the window
    class Panel
    {
    public:
        virtual ~Panel() = default;
        virtual void paintBehind (juce::Graphics&, juce::Component&) = 0;   // the still picture under a component
        virtual const Art& art() const = 0;
        virtual void touched (int param) = 0;                               // the hand moved this control
    };

    class PartComponent : public juce::Component
    {
    public:
        PartComponent (Panel& p, const Part& part) : panel (p), info (part)
        {
            setOpaque (true);
            setRepaintsOnMouseActivity (false);
        }

        const Part& part() const { return info; }

    protected:
        Panel& panel;
        const Part info;
    };

    // A knob, a lamp button, a slide switch or a lamp alone: what stands on a parameter
    class ParamControl : public PartComponent
    {
    public:
        ParamControl (Panel& panel, juce::AudioProcessorValueTreeState& state, const Part& part);

        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    private:
        bool isKnob() const { return info.kind == Kind::Knob; }
        int position() const;                       // a switch's position
        bool lit() const;                           // a lamp's
        void setPosition (int position);
        void setNormalised (float value);

        juce::RangedAudioParameter* parameter = nullptr;
        float shown = -1.0f, dragStart = 0.0f;
        bool dragging = false;
    };

    // A button with an action: AUTO, HOLD, CHORD, the programmer's, the arrows beside the display. Its lamp (when it
    // has one) is lit while `litWhen` says so; `blinking` makes it flash (WRITE waiting for its slot).
    class PushButton : public PartComponent
    {
    public:
        PushButton (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        std::function<void()> onClick;
        std::function<int()> litWhen;               // 0 dark, 1 lit, 2 blinking
        void sync (bool blinkPhase);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool down = false, lit = false;
    };

    // A lever: dragged up and down; the pitch lever springs back to its middle when let go
    class Lever : public PartComponent
    {
    public:
        Lever (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        std::function<float()> value;               // -1 ... 1 (the pitch lever), 0 ... 1 (the modulation lever)
        std::function<void (float)> setValue;
        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool bipolar() const                        { return info.action == kBendLever; }
        float positionFor (float y) const;
        float shown = -2.0f;
    };

    class Display : public PartComponent
    {
    public:
        Display (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        void setLines (const juce::String& upper, const juce::String& lower);
        std::function<void()> onClick;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        juce::String upperLine, lowerLine;
    };
}
