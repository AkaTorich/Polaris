#include "controls.h"

#include "engine/calibration.h"

namespace polaris::ui
{
    namespace
    {
        constexpr float kDragPixels = 220.0f;       // a knob's whole turn, in pixels of the mouse's way
    }

    ParamControl::ParamControl (Panel& p, juce::AudioProcessorValueTreeState& state, const Part& part)
        : PartComponent (p, part), parameter (state.getParameter (paramId (part.param)))
    {
    }

    void ParamControl::sync()
    {
        const float value = parameter != nullptr ? parameter->getValue() : 0.0f;
        if (value != shown)
        {
            shown = value;
            repaint();
        }
    }

    int ParamControl::position() const
    {
        return parameter != nullptr ? juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue())) : 0;
    }

    bool ParamControl::lit() const
    {
        if (info.kind == Kind::Led)
        {
            // OSC 2 DETUNE's lamp: lit whenever the second oscillator is detuned (out of the knob's dead zone)
            const float value = parameter != nullptr ? parameter->convertFrom0to1 (parameter->getValue()) : 0.5f;
            return std::abs (value - 0.5f) > (float) cal::kDetuneDeadZone;
        }
        return position() == info.position;
    }

    void ParamControl::setNormalised (float value)
    {
        if (parameter == nullptr)
            return;
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value));
        panel.touched (info.param);
        sync();
    }

    void ParamControl::setPosition (int position)
    {
        if (parameter == nullptr)
            return;
        const auto& p = polaris::info (info.param);
        const float value = juce::jlimit (p.minimum, p.maximum, (float) position);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
        panel.touched (info.param);
        sync();
    }

    void ParamControl::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        const auto bounds = getLocalBounds().toFloat();
        const auto& art = panel.art();
        if (isKnob())
            art.drawKnob (g, bounds, info, juce::jmax (0.0f, shown));
        else if (info.kind == Kind::Slide)
            art.drawSlide (g, bounds, info, position());
        else if (info.kind == Kind::Led)
            art.drawLed (g, bounds, info, lit());
        else
            art.drawButton (g, bounds, info, false, lit());
    }

    void ParamControl::mouseDown (const juce::MouseEvent& e)
    {
        if (parameter == nullptr || e.mods.isPopupMenu() || info.kind == Kind::Led)
            return;
        if (isKnob())
        {
            dragging = true;
            dragStart = parameter->getValue();
            parameter->beginChangeGesture();
            panel.touched (info.param);
        }
        else if (info.kind == Kind::Lamp)
            // a lamp button: its position; pressed while lit, a button that toggles lets go (0)
            setPosition (info.toggles && lit() ? 0 : info.position);
        else
        {
            // a slide switch: the handle goes to the position nearest the click
            const int positions = positionsOf (info);
            const float travel = (float) getWidth() - (float) getHeight();
            const float along = (e.position.x - (float) getHeight() * 0.5f) / juce::jmax (1.0f, travel);
            setPosition (juce::jlimit (0, positions - 1, juce::roundToInt (along * (float) (positions - 1))));
        }
    }

    void ParamControl::mouseDrag (const juce::MouseEvent& e)
    {
        if (! dragging)
            return;
        const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
        setNormalised (dragStart - (float) e.getDistanceFromDragStartY() / kDragPixels * fine);
    }

    void ParamControl::mouseUp (const juce::MouseEvent&)
    {
        if (dragging && parameter != nullptr)
            parameter->endChangeGesture();
        dragging = false;
    }

    void ParamControl::mouseDoubleClick (const juce::MouseEvent&)
    {
        if (parameter == nullptr || ! isKnob())
            return;
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
        parameter->endChangeGesture();
        panel.touched (info.param);
        sync();
    }

    void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        if (parameter == nullptr || wheel.deltaY == 0.0f)
            return;
        if (isKnob())
        {
            parameter->beginChangeGesture();
            setNormalised (parameter->getValue() + (wheel.deltaY > 0.0f ? 1.0f : -1.0f) * (e.mods.isShiftDown() ? 0.002f : 0.01f));
            parameter->endChangeGesture();
        }
        else if (info.kind == Kind::Slide)
            setPosition (position() + (wheel.deltaY > 0.0f ? 1 : -1));
    }

    // ---- buttons ----

    void PushButton::sync (bool blinkPhase)
    {
        const int state = litWhen ? litWhen() : 0;
        const bool now = state == 1 || (state == 2 && blinkPhase);
        if (now != lit)
        {
            lit = now;
            repaint();
        }
    }

    void PushButton::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawButton (g, getLocalBounds().toFloat(), info, down, lit);
    }

    void PushButton::mouseDown (const juce::MouseEvent&)
    {
        down = true;
        repaint();
        if (onClick)
            onClick();
    }

    void PushButton::mouseUp (const juce::MouseEvent&)
    {
        down = false;
        repaint();
    }

    // ---- levers ----

    void Lever::sync()
    {
        const float now = value ? value() : 0.0f;
        if (now != shown)
        {
            shown = now;
            repaint();
        }
    }

    float Lever::positionFor (float y) const
    {
        // the handle's travel: the part's height less the handle's
        const float travel = (float) getHeight() * 0.62f;
        const float top = ((float) getHeight() - travel) * 0.5f;
        const float along = juce::jlimit (0.0f, 1.0f, 1.0f - (y - top) / travel);     // 0 at the bottom, 1 at the top
        return bipolar() ? along * 2.0f - 1.0f : along;
    }

    void Lever::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        const float v = juce::jmax (bipolar() ? -1.0f : 0.0f, shown);
        panel.art().drawLever (g, getLocalBounds().toFloat(), info, bipolar() ? (v + 1.0f) * 0.5f : v);
    }

    void Lever::mouseDown (const juce::MouseEvent& e)
    {
        if (setValue)
            setValue (positionFor (e.position.y));
        sync();
    }

    void Lever::mouseDrag (const juce::MouseEvent& e)
    {
        if (setValue)
            setValue (positionFor (e.position.y));
        sync();
    }

    void Lever::mouseUp (const juce::MouseEvent&)
    {
        // the pitch lever springs back to its middle
        if (bipolar() && setValue)
            setValue (0.0f);
        sync();
    }

    // ---- the display ----

    void Display::setLines (const juce::String& upper, const juce::String& lower)
    {
        if (upper != upperLine || lower != lowerLine)
        {
            upperLine = upper;
            lowerLine = lower;
            repaint();
        }
    }

    void Display::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawDisplay (g, getLocalBounds().toFloat(), info, upperLine, lowerLine);
    }

    void Display::mouseDown (const juce::MouseEvent&)
    {
        if (onClick)
            onClick();
    }
}
