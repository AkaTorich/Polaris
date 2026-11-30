#include "art.h"

#if __has_include (<PolarisFonts.h>)
 #include <PolarisFonts.h>
 #define POLARIS_HAS_FONTS 1
#endif

namespace polaris::ui
{
    namespace
    {
        constexpr float kPi = 3.14159265f;
        const juce::Colour kCaseTop (0xff16161a), kCaseLow (0xff060607),
                           kPlateTop (0xffbcc1c5), kPlateLow (0xffa9aeb2), kPlateEdge (0xff5d6266), kPrint (0xff121212),
                           kLeverTop (0xff2c2d30), kLeverLow (0xff1b1c1e), kLeverEdge (0xff4b4c50), kLeverPrint (0xffd9d9d6),
                           kLampOn (0xffff3424), kLampOff (0xff4a130d), kLogo (0xffe9e9e6);

        void fitted (juce::Graphics& g, const juce::Image& image, Place bounds)
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);                        // a picture is drawn as strongly as the last colour set
            g.drawImage (image, bounds);
        }

        bool onLeverPlate (const Part& part)
        {
            return kLeverPlate.contains (part.place.getCentre());
        }

        // A picture strip's frame for a position 0 ... 1, top to bottom
        void frameOf (juce::Graphics& g, const Picture& picture, Place bounds, float position)
        {
            const auto& image = picture.image;
            const int frames = juce::jmax (1, picture.frames);
            const int frameHeight = image.getHeight() / frames;
            const int frame = juce::jlimit (0, frames - 1, juce::roundToInt (position * (float) (frames - 1)));
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImage (image, juce::roundToInt (bounds.getX()), juce::roundToInt (bounds.getY()),
                         juce::roundToInt (bounds.getWidth()), juce::roundToInt (bounds.getHeight()),
                         0, frame * frameHeight, image.getWidth(), frameHeight);
        }
    }

    Place lampPlace (Place button)
    {
        const float size = juce::jmax (3.0f, button.getHeight() * 0.27f);
        return Place (size, size).withCentre ({ button.getCentreX(), button.getY() + button.getHeight() * 0.3f });
    }

    Art::Art()
    {
       #if POLARIS_HAS_FONTS
        panelFace = juce::Typeface::createSystemTypefaceFor (polarisfonts::PolarisPanel_ttf, (size_t) polarisfonts::PolarisPanel_ttfSize);
        displayFace = juce::Typeface::createSystemTypefaceFor (polarisfonts::Afterglow_ttf, (size_t) polarisfonts::Afterglow_ttfSize);
       #endif
    }

    juce::Font Art::panelFont (float height) const
    {
        if (panelFace != nullptr)
            return juce::Font (juce::FontOptions (panelFace).withHeight (height));
        return juce::Font (juce::FontOptions (height, juce::Font::bold));
    }

    juce::Font Art::displayFont (float height) const
    {
        if (displayFace != nullptr)
            return juce::Font (juce::FontOptions (displayFace).withHeight (height));
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height, juce::Font::bold));
    }

    // ---- places ----

    Place Art::place (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->placed)
                    return look->place;
        return part.place;
    }

    bool Art::hidden (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                return look->hidden;
        return false;
    }

    float Art::sweep (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->hasSweep)
                    return look->sweep;
        return kSweepDegrees;
    }

    // ---- the still picture ----

    juce::Image Art::backdrop (float pixels) const
    {
        juce::Image image (juce::Image::RGB, juce::jmax (1, juce::roundToInt (width() * pixels)),
                           juce::jmax (1, juce::roundToInt (height() * pixels)), true, juce::SoftwareImageType());
        juce::Graphics g (image);
        if (current != nullptr && current->panel.isValid())
        {
            g.fillAll (juce::Colours::black);
            fitted (g, current->panel, image.getBounds().toFloat());
            return image;
        }
        g.addTransform (juce::AffineTransform::scale (pixels));
        drawPlate (g);
        return image;
    }

    void Art::drawPlate (juce::Graphics& g) const
    {
        const Place all (0.0f, 0.0f, (float) kWidth, (float) kHeight);
        // the black case
        g.setGradientFill (juce::ColourGradient (kCaseTop, 0.0f, 0.0f, kCaseLow, 0.0f, (float) kHeight, false));
        g.fillRect (all);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (0.0f, 0.0f, (float) kWidth, 1.5f);
        g.setColour (juce::Colours::black);
        g.drawRect (all, 1.0f);

        // the name: outlined, slanted letters, as the instrument's own mark is drawn
        {
            juce::GlyphArrangement letters;
            letters.addLineOfText (panelFont (70.0f).withExtraKerningFactor (0.06f), "POLARIS", 44.0f, 76.0f);
            juce::Path outline;
            letters.createPath (outline);
            outline.applyTransform (juce::AffineTransform (1.0f, -0.22f, 0.22f * 76.0f, 0.0f, 1.0f, 0.0f));
            g.setColour (kLogo);
            g.strokePath (outline, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // the plates
        for (const auto& section : sections())
        {
            const Place box = section.box;
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (box.translated (0.0f, 1.5f), 7.0f);
            g.setGradientFill (juce::ColourGradient (kPlateTop, 0.0f, box.getY(), kPlateLow, 0.0f, box.getBottom(), false));
            g.fillRoundedRectangle (box, 7.0f);
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawLine (box.getX() + 7.0f, box.getY() + 0.8f, box.getRight() - 7.0f, box.getY() + 0.8f, 0.8f);
            g.setColour (kPlateEdge.withAlpha (0.9f));
            g.drawRoundedRectangle (box.reduced (0.5f), 7.0f, 1.0f);
            g.setColour (kPrint);
            g.setFont (panelFont (12.0f).withExtraKerningFactor (0.14f));
            const float y = section.titleOnTop ? box.getY() + 14.0f : box.getBottom() - 14.0f;
            g.drawText (section.title, Place (box.getX(), y - 8.0f, box.getWidth(), 16.0f), juce::Justification::centred, false);
        }
        // MODULATION's three columns
        g.setColour (kPrint.withAlpha (0.8f));
        for (const float x : { 444.0f, 548.0f })
            g.drawLine (x, 112.0f, x, 410.0f, 0.9f);

        for (const auto& caption : captions())
        {
            g.setFont (panelFont (caption.size).withExtraKerningFactor (0.1f));
            g.drawText (caption.text, Place (caption.x - 90.0f, caption.y - caption.size * 0.6f, 180.0f, caption.size * 1.2f),
                        juce::Justification::centred, false);
        }

        // the levers' dark plate, its slots
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (kLeverPlate.translated (0.0f, 1.5f), 6.0f);
        g.setGradientFill (juce::ColourGradient (kLeverTop, 0.0f, kLeverPlate.getY(), kLeverLow, 0.0f, kLeverPlate.getBottom(), false));
        g.fillRoundedRectangle (kLeverPlate, 6.0f);
        g.setColour (kLeverEdge);
        g.drawRoundedRectangle (kLeverPlate.reduced (0.5f), 6.0f, 1.0f);

        // every part's lettering
        for (const auto& part : parts())
        {
            const Place at = part.place;
            const auto centre = at.getCentre();
            const bool light = onLeverPlate (part);
            g.setColour (light ? kLeverPrint : kPrint);
            switch (part.kind)
            {
                case Kind::Knob:
                    g.setFont (panelFont (9.0f).withExtraKerningFactor (0.08f));
                    g.drawText (part.label, Place (centre.x - 60.0f, at.getY() - 15.0f, 120.0f, 11.0f), juce::Justification::centred, false);
                    break;
                case Kind::Lamp:
                case Kind::Button:
                    if (part.label.isNotEmpty())
                    {
                        g.setFont (panelFont (8.5f).withExtraKerningFactor (0.08f));
                        g.drawText (part.label, Place (centre.x - 40.0f, at.getY() - 14.0f, 80.0f, 10.0f), juce::Justification::centred, false);
                    }
                    break;
                case Kind::Slide:
                {
                    g.setFont (panelFont (8.0f).withExtraKerningFactor (0.08f));
                    g.drawText (part.label, Place (centre.x - 50.0f, at.getY() - 13.0f, 100.0f, 10.0f), juce::Justification::centred, false);
                    // the positions' names under the slot
                    const auto names = choicesOf (part.param);
                    const int positions = names.size();
                    const float travel = at.getWidth() - at.getHeight();
                    g.setFont (panelFont (6.5f).withExtraKerningFactor (0.06f));
                    for (int p = 0; p < positions; ++p)
                    {
                        const float x = at.getX() + at.getHeight() * 0.5f + travel * (float) p / (float) juce::jmax (1, positions - 1);
                        g.drawText (names[p].toUpperCase(), Place (x - 24.0f, at.getBottom() + 1.0f, 48.0f, 8.0f), juce::Justification::centred, false);
                    }
                    break;
                }
                case Kind::Lever:
                {
                    g.setFont (panelFont (8.0f).withExtraKerningFactor (0.08f));
                    g.drawText (part.label, Place (centre.x - 30.0f, at.getY() - 10.0f, 60.0f, 9.0f), juce::Justification::centred, false);
                    // its slot
                    const float travel = at.getHeight() * 0.62f;
                    const Place slot (centre.x - 3.5f, centre.y - travel * 0.5f - 4.0f, 7.0f, travel + 8.0f);
                    g.setColour (juce::Colours::black);
                    g.fillRoundedRectangle (slot, 3.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.12f));
                    g.drawRoundedRectangle (slot.translated (0.0f, 0.6f), 3.0f, 0.7f);
                    if (part.action == kBendLever)
                    {
                        g.setColour (kLeverPrint.withAlpha (0.7f));
                        g.drawLine (centre.x - 12.0f, centre.y, centre.x - 7.0f, centre.y, 1.0f);
                    }
                    break;
                }
                default:
                    break;
            }
        }

        // the mark at the lower right: a pole star and the words
        {
            const auto centre = juce::Point<float> (kMark.getX() + 24.0f, kMark.getCentreY());
            juce::Path star;
            for (int k = 0; k < 8; ++k)
            {
                const float radius = k % 2 == 0 ? 19.0f : 5.0f;
                const float angle = (float) k * kPi / 4.0f;
                const juce::Point<float> p (centre.x + std::sin (angle) * radius, centre.y - std::cos (angle) * radius);
                if (k == 0)
                    star.startNewSubPath (p);
                else
                    star.lineTo (p);
            }
            star.closeSubPath();
            g.setColour (kLogo);
            g.strokePath (star, juce::PathStrokeType (1.4f, juce::PathStrokeType::mitered));
            g.setFont (panelFont (13.0f).withExtraKerningFactor (0.22f));
            g.drawText ("POLYPHONIC", Place (centre.x + 30.0f, centre.y - 17.0f, 220.0f, 16.0f), juce::Justification::centredLeft, false);
            g.drawText ("SYNTHESIZER", Place (centre.x + 30.0f, centre.y + 1.0f, 220.0f, 16.0f), juce::Justification::centredLeft, false);
        }
    }

    // ---- the moving parts ----

    void Art::drawKnob (juce::Graphics& g, Place bounds, const Part& part, float position) const
    {
        const float degrees = (juce::jlimit (0.0f, 1.0f, position) - 0.5f) * sweep (part);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            if (picture->frames > 1)
            {
                frameOf (g, *picture, bounds, position);
                return;
            }
            // one picture pointing straight up, turned about its middle
            const auto& image = picture->image;
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImageTransformed (image, juce::AffineTransform::scale (bounds.getWidth() / (float) image.getWidth(),
                                                                         bounds.getHeight() / (float) image.getHeight())
                                               .translated (bounds.getX(), bounds.getY())
                                               .rotated (degrees * kPi / 180.0f, bounds.getCentreX(), bounds.getCentreY()));
            return;
        }

        const auto centre = bounds.getCentre();
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float angle = degrees * kPi / 180.0f;
        auto disc = [&] (float radius, juce::Point<float> at) { return Place (radius * 2.0f, radius * 2.0f).withCentre (at); };

        // the shadow, the black skirt, the cap, the white line
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (disc (r * 0.96f, centre.translated (r * 0.05f, r * 0.1f)));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2e30), centre.x, centre.y - r, juce::Colour (0xff060606), centre.x, centre.y + r, false));
        g.fillEllipse (disc (r * 0.94f, centre));
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawEllipse (disc (r * 0.92f, centre), 0.9f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3c3f), centre.x - r * 0.3f, centre.y - r * 0.7f, juce::Colour (0xff0b0b0c), centre.x + r * 0.3f, centre.y + r * 0.7f, false));
        g.fillEllipse (disc (r * 0.7f, centre));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (disc (r * 0.7f, centre), 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.drawLine (centre.x + std::sin (angle) * r * 0.18f, centre.y - std::cos (angle) * r * 0.18f,
                    centre.x + std::sin (angle) * r * 0.9f, centre.y - std::cos (angle) * r * 0.9f, juce::jmax (1.4f, r * 0.1f));
    }

    void Art::drawSlide (juce::Graphics& g, Place bounds, const Part& part, int position) const
    {
        const int positions = juce::jmax (2, positionsOf (part));
        position = juce::jlimit (0, positions - 1, position);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            frameOf (g, *picture, bounds, (float) position / (float) (positions - 1));
            return;
        }

        const float u = bounds.getHeight() / 22.0f;
        const Place slot = bounds.reduced (2.0f * u, 6.0f * u);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (slot.translated (0.0f, 0.8f * u), 2.5f * u, 1.0f * u);
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (slot, 2.5f * u);
        const float handleWidth = bounds.getHeight() * 1.05f;
        const float travel = bounds.getWidth() - handleWidth - 2.0f * u;
        const float x = bounds.getX() + u + travel * (float) position / (float) (positions - 1);
        const Place handle (x, bounds.getY() + 2.0f * u, handleWidth, bounds.getHeight() - 4.0f * u);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (handle.translated (0.6f * u, 1.4f * u), 2.0f * u);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5b5e), 0.0f, handle.getY(), juce::Colour (0xff1a1a1b), 0.0f, handle.getBottom(), false));
        g.fillRoundedRectangle (handle, 2.0f * u);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        for (int ridge = 1; ridge < 4; ++ridge)
        {
            const float rx = handle.getX() + handle.getWidth() * (float) ridge / 4.0f;
            g.drawLine (rx, handle.getY() + 3.0f * u, rx, handle.getBottom() - 3.0f * u, 0.9f * u);
        }
    }

    void Art::drawCap (juce::Graphics& g, Place bounds, bool down) const
    {
        const float u = juce::jmin (bounds.getHeight() / 26.0f, bounds.getWidth() / 34.0f);
        const Place body = bounds.reduced (2.0f * u);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (body.translated (0.0f, 1.6f * u), 3.0f * u);
        const Place face = down ? body.translated (0.0f, 1.0f * u) : body;
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0xff202022 : 0xff343437), 0.0f, face.getY(), juce::Colour (0xff09090a), 0.0f, face.getBottom(), false));
        g.fillRoundedRectangle (face, 3.0f * u);
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.drawLine (face.getX() + 3.0f * u, face.getY() + 0.7f * u, face.getRight() - 3.0f * u, face.getY() + 0.7f * u, 0.8f * u);
    }

    void Art::drawLamp (juce::Graphics& g, Place bounds, bool lit) const
    {
        if (lit)
        {
            g.setColour (kLampOn.withAlpha (0.28f));
            g.fillEllipse (bounds.expanded (bounds.getWidth() * 0.6f));
            g.setColour (kLampOn);
            g.fillEllipse (bounds);
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillEllipse (bounds.reduced (bounds.getWidth() * 0.34f).translated (-bounds.getWidth() * 0.1f, -bounds.getHeight() * 0.1f));
        }
        else
        {
            g.setColour (kLampOff);
            g.fillEllipse (bounds);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (bounds, 0.6f);
        }
    }

    void Art::drawButton (juce::Graphics& g, Place bounds, const Part& part, bool down, bool lit) const
    {
        juce::Image cap;
        juce::Image litLamp;
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            if (look != nullptr && (down ? look->second : look->first).isValid())
                cap = down ? look->second : look->first;
            else
                cap = down ? current->buttonDown : current->buttonUp;
            litLamp = current->lampOn;
        }
        if (cap.isValid())
            fitted (g, cap, bounds);
        else
            drawCap (g, bounds, down);

        const bool hasLamp = part.kind == Kind::Lamp || part.lamp;
        if (hasLamp)
        {
            const Place spot = lampPlace (bounds).translated (0.0f, down ? bounds.getHeight() / 26.0f : 0.0f);
            if (lit && litLamp.isValid())
                fitted (g, litLamp, spot.expanded (spot.getWidth() * 0.6f));
            else if (lit || ! cap.isValid())
                drawLamp (g, spot, lit);
        }
        if (part.sign != 0)
        {
            const float u = juce::jmin (bounds.getHeight() / 26.0f, bounds.getWidth() / 34.0f);
            const auto centre = bounds.getCentre().translated (0.0f, down ? 1.0f * u : 0.0f);
            juce::Path arrow;
            const float s = 4.5f * u * (float) part.sign;
            arrow.addTriangle (centre.x - s, centre.y - 5.0f * u, centre.x - s, centre.y + 5.0f * u, centre.x + s, centre.y);
            g.setColour (juce::Colour (0xffe8e6e0));
            g.fillPath (arrow);
        }
    }

    void Art::drawLed (juce::Graphics& g, Place bounds, const Part& part, bool lit) const
    {
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            const auto& own = look != nullptr ? (lit ? look->second : look->first) : juce::Image();
            const auto& picture = own.isValid() ? own : (lit ? current->ledOn : current->ledOff);
            if (picture.isValid())
            {
                fitted (g, picture, bounds);
                return;
            }
        }
        drawLamp (g, bounds.reduced (bounds.getWidth() * 0.15f), lit);
    }

    void Art::drawLever (juce::Graphics& g, Place bounds, const Part& part, float position) const
    {
        const float travel = bounds.getHeight() * 0.62f;
        const float handleHeight = bounds.getHeight() * 0.26f;
        const float y = bounds.getCentreY() + travel * 0.5f - travel * juce::jlimit (0.0f, 1.0f, position);
        const Place handle (bounds.getX() + bounds.getWidth() * 0.06f, y - handleHeight * 0.5f, bounds.getWidth() * 0.88f, handleHeight);
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            const Picture* picture = look != nullptr && look->image.valid() ? &look->image : (current->lever.valid() ? &current->lever : nullptr);
            if (picture != nullptr)
            {
                fitted (g, picture->image, handle);
                return;
            }
        }
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (handle.translated (0.0f, 2.0f), 3.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4b4e), 0.0f, handle.getY(), juce::Colour (0xff111112), 0.0f, handle.getBottom(), false));
        g.fillRoundedRectangle (handle, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        for (int ridge = 1; ridge < 4; ++ridge)
        {
            const float ry = handle.getY() + handle.getHeight() * (float) ridge / 4.0f;
            g.drawLine (handle.getX() + 4.0f, ry, handle.getRight() - 4.0f, ry, 0.8f);
        }
    }

    void Art::drawDisplay (juce::Graphics& g, Place bounds, const Part& part, const juce::String& upper, const juce::String& lower) const
    {
        const auto ink = current != nullptr ? current->displayInk : juce::Colour (kDisplayInk);
        // the display's own picture (the window, unlit), the skin's, or the built-in drawing
        juce::Image picture;
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            picture = look != nullptr && look->image.valid() ? look->image.image : current->display;
        }
        if (picture.isValid())
            fitted (g, picture, bounds);
        else
        {
            g.setColour (juce::Colour (0xff2a2a2c));
            g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.1f);
            g.setColour (current != nullptr ? current->displayGround : juce::Colour (kDisplayGround));
            g.fillRoundedRectangle (bounds.reduced (bounds.getHeight() * 0.06f), bounds.getHeight() * 0.08f);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.fillRect (bounds.reduced (bounds.getHeight() * 0.1f).withHeight (bounds.getHeight() * 0.25f));
        }
        if (upper.isEmpty() && lower.isEmpty())
            return;
        const Place inner = bounds.reduced (bounds.getHeight() * 0.2f, bounds.getHeight() * 0.12f);
        const float row = inner.getHeight() * 0.5f;
        g.setFont (displayFont (row * 0.82f));
        g.setColour (ink.withAlpha (0.78f));
        g.drawText (upper.toUpperCase(), inner.withHeight (row), juce::Justification::centredLeft, true);
        g.setColour (ink);
        g.drawText (lower.toUpperCase(), inner.withTrimmedTop (row), juce::Justification::centredLeft, true);
    }
}
