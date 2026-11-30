#include "skin.h"

#include "art.h"
#include "plugin/presets.h"

namespace polaris::ui
{
    namespace
    {
        juce::String colourText (juce::Colour colour)
        {
            return "#" + colour.toDisplayString (false).toLowerCase();
        }

        bool save (const juce::Image& image, const juce::File& file)
        {
            return skinlib::savePng (image, file);
        }

        // A picture of moving parts, four pixels to a unit, on a clear ground
        juce::Image drawn (float w, float h, const std::function<void (juce::Graphics&)>& draw)
        {
            return skinlib::drawn (w, h, 4.0f, draw);
        }

        // Written into a skin's folder beside the template: what to draw and how the program uses it
        const char* const kSkinGuide =
            "A skin for Polaris: how to draw it\n"
            "==================================\n\n"
            "The window is one still picture of the instrument (panel.png) with the moving parts laid over it by the\n"
            "program: knobs it turns, square buttons whose red lamps it lights, slide switches and levers it moves, the\n"
            "display it writes on. guide.png shows where every part stands and its name; skin.xml lists the same parts\n"
            "with their places.\n\n"
            "1. panel.png - the whole instrument seen straight from above, with no perspective, in any light you like\n"
            "   (a photograph of the unit in a darkened room, for one). Leave out everything that moves: no knobs, no\n"
            "   buttons, no switch handles, no lever handles; the lever slots and the display's place stay empty.\n"
            "   Lettering, the grey plates, the case, its shadows stay in. Keep the proportions of the template (width :\n"
            "   height as in skin.xml) or change width and height there. Any pixel size will do: a picture is stretched\n"
            "   onto its place.\n"
            "2. The parts, each on a transparent ground, lit as they would be in that scene:\n"
            "   knob.png - a knob POINTING STRAIGHT UP; the program turns it. If the light on it must not turn with it,\n"
            "     draw a strip of frames instead, top to bottom, from the knob's left end to its right end, and write\n"
            "     frames=\"64\" (or how many) in its line of skin.xml.\n"
            "   button_up.png / button_down.png - a square button's cap, not pressed and pressed, its small lamp dark.\n"
            "   lamp_on.png - the small round lamp lit (red, with its glow), laid by the program over the cap's lamp.\n"
            "   led_off.png / led_on.png - the lamp alone beside OSC 2 DETUNE, dark and lit.\n"
            "   slide2.png, slide3.png - a slide switch: a strip of frames, top to bottom, its handle at the left\n"
            "     position first, then the next one to the right.\n"
            "   lever.png - a lever's handle seen from above; the program moves it up and down its slot.\n"
            "   display.png - the display's window with its frame, unlit (dark glass); the program writes the preset's\n"
            "     name and the values over it in the colour of <display ink=\"#..\">.\n"
            "3. Every part can be moved, resized, given pictures of its own or hidden: its <part> line in skin.xml takes\n"
            "   x and y (the centre), w and h, sweep (a knob's turn in degrees), image / frames, up / down, off / on,\n"
            "   hidden=\"1\". So the picture decides where things are: draw first, then set the places to match it.\n"
            "4. <display image=\"display.png\" ground=\"#..\" ink=\"#..\"/> gives the display's picture and the colour of\n"
            "   its letters (ground is used only when there is no picture).\n\n"
            "Put the folder into Documents\\Polaris\\Skins and choose it in the display's menu (Skin). While it is on, the\n"
            "window reads the folder again whenever a file in it changes: save a picture and see it.\n";

        // Written beside it: what to ask a picture-making assistant for, message by message
        const char* const kSkinPrompt =
            "Requests for a picture-making assistant (ChatGPT): a photorealistic skin for Polaris\n"
            "====================================================================================\n\n"
            "Send them one at a time. Attach guide.png and panel.png from this folder to the first one, and the\n"
            "picture it returned to each of the next, so every part is lit like the panel.\n\n"
            "--- 1: the panel ---\n"
            "Attached: guide.png (the layout: every part's place is a magenta frame with its name) and panel.png (the\n"
            "same layout drawn plainly). Make a photorealistic picture of this instrument: an American eight-voice\n"
            "polyphonic analog synthesizer of 1979, a black case with light grey control plates that have rounded\n"
            "corners and black printed lettering, a dark grey plate with levers at the lower left, photographed from\n"
            "straight above with no perspective and no lens distortion, in a darkened room: one soft warm light from\n"
            "the upper left, deep shadows around the case, fine scratches, dust and wear of an instrument that has\n"
            "been played for forty-five years. Keep EXACTLY the layout, proportions (1560 : 560) and lettering of\n"
            "panel.png: every label stays where it is, readable, the name POLARIS in outlined slanted letters at the\n"
            "upper left, no other brand names or logos. Leave out everything that moves: where a knob stands show only\n"
            "its bare shaft hole, where a button stands its empty square opening, where a switch stands its empty slot,\n"
            "the lever slots empty; where the display stands only the plain black strip (the display is a picture of\n"
            "its own). The picture fills the frame edge to edge, 3120 x 1120 pixels. Save as panel.png.\n\n"
            "--- 2: the knob ---\n"
            "For the panel you made: one black knob with a white line, alone on a fully transparent ground, seen from\n"
            "straight above, lit by the same light, POINTING STRAIGHT UP (its white line at twelve o'clock), a square\n"
            "picture with the knob touching the edges, 256 x 256. Save as knob.png.\n\n"
            "--- 3: the buttons ---\n"
            "On a transparent ground, from straight above, lit the same way: button_up.png / button_down.png - a square\n"
            "black push button with a small dark red round lamp set in its upper middle, not pressed and pressed in,\n"
            "136 x 104; lamp_on.png - that small lamp alone, lit bright red with a soft glow around it, 64 x 64;\n"
            "led_off.png / led_on.png - a small round red lamp in the panel, dark and lit, 40 x 40.\n\n"
            "--- 4: the switches and levers ---\n"
            "On a transparent ground, from straight above, lit the same way. slide3.png: a small black slide switch\n"
            "handle in a dark slot, three frames stacked top to bottom in one picture 264 x 264 (each 264 x 88): the\n"
            "handle at the left, in the middle, at the right. slide2.png: two frames, 200 x 176 (each 200 x 88): left,\n"
            "right. lever.png: a lever's black ribbed handle, 120 x 72.\n\n"
            "--- 5: the display ---\n"
            "display.png - a small segment display window of the instrument's era, unlit: dark smoked red glass in a\n"
            "thin black bezel set into the black strip, a faint reflection of the light from the upper left, no digits\n"
            "on it, 1408 x 208 pixels. The program writes the red letters over it.\n\n"
            "Put every picture into this folder under these names. If the panel came out with parts in other places\n"
            "than guide.png shows, change x, y, w, h of those parts' lines in skin.xml to match the picture.\n";

        // The first part of a kind: the one the kind's picture is drawn from
        const Part& sample (Kind kind, int positions = 0)
        {
            for (const auto& part : parts())
                if (part.kind == kind && (positions == 0 || positionsOf (part) == positions))
                    return part;
            return parts().front();
        }
    }

    const Picture* Skin::pictureFor (const Part& part) const
    {
        if (const auto* look = lookOf (part))
            if (look->image.valid())
                return &look->image;
        const Picture* picture = nullptr;
        switch (part.kind)
        {
            case Kind::Knob:    picture = &knob; break;
            case Kind::Slide:   picture = positionsOf (part) == 3 ? &slide3 : &slide2; break;
            default:            break;
        }
        return picture != nullptr && picture->valid() ? picture : nullptr;
    }

    juce::File Skin::skinsFolder()
    {
        return skinlib::skinsFolder (dataFolder());
    }

    juce::StringArray Skin::available()
    {
        return skinlib::available (dataFolder());
    }

    std::unique_ptr<Skin> Skin::load (const juce::File& folder)
    {
        // the parts Polaris has, each with its place in the built-in look; a switch's own picture has a frame for
        // each position, the lamp's two pictures are off and on
        auto file = skinlib::SkinFile::read (folder, (float) kWidth, (float) kHeight,
                                             [] (const juce::String& id, skinlib::PartInfo& info)
                                             {
                                                 const auto* part = partFor (id);
                                                 if (part == nullptr)
                                                     return false;
                                                 info.place = part->place;
                                                 info.frames = part->kind == Kind::Slide ? positionsOf (*part) : 1;
                                                 info.offOn = part->kind == Kind::Led;
                                                 return true;
                                             });
        if (file == nullptr)
            return nullptr;

        auto skin = std::make_unique<Skin>();
        static_cast<skinlib::SkinFile&> (*skin) = std::move (*file);
        skin->knob = skin->picture ("knob");
        skin->lever = skin->picture ("lever");
        // a <slide> without its positions is the two-position one
        skin->slide2 = skin->picture (skin->has ("slide:2") ? "slide:2" : "slide", "image", 2);
        skin->slide3 = skin->picture ("slide:3", "image", 3);
        skin->buttonUp = skin->image ("button", "up");
        skin->buttonDown = skin->image ("button", "down");
        skin->lampOn = skin->image ("lamp", "on");
        skin->ledOff = skin->image ("led", "off");
        skin->ledOn = skin->image ("led", "on");
        skin->display = skin->image ("display", "image");
        skin->displayGround = skin->colour ("display", "ground", skin->displayGround);
        skin->displayInk = skin->colour ("display", "ink", skin->displayInk);
        return skin;
    }

    bool exportSkin (const juce::File& folder)
    {
        if (! folder.createDirectory())
            return false;

        // the built-in drawing, not a skin that may be on now
        Art plain;
        bool ok = save (plain.backdrop (2.0f), folder.getChildFile ("panel.png"));

        juce::XmlElement xml ("skin");
        xml.setAttribute ("name", folder.getFileName());
        xml.setAttribute ("width", kWidth);
        xml.setAttribute ("height", kHeight);
        xml.createNewChildElement ("panel")->setAttribute ("image", "panel.png");

        {
            const Part& part = sample (Kind::Knob);
            const Place box = part.place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawKnob (g, box, part, 0.5f); }),
                       folder.getChildFile ("knob.png")) && ok;
            auto* e = xml.createNewChildElement ("knob");
            e->setAttribute ("image", "knob.png");
            e->setAttribute ("frames", 1);
        }
        {
            // the cap with its lamp dark, pressed and not; the lamp lit alone
            const Place box = sample (Kind::Lamp).place.withZeroOrigin();
            auto* e = xml.createNewChildElement ("button");
            for (int down = 0; down < 2; ++down)
            {
                const juce::String file = down == 1 ? "button_down.png" : "button_up.png";
                ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g)
                           {
                               plain.drawCap (g, box, down == 1);
                               plain.drawLamp (g, lampPlace (box).translated (0.0f, down == 1 ? box.getHeight() / 26.0f : 0.0f), false);
                           }), folder.getChildFile (file)) && ok;
                e->setAttribute (down == 1 ? "down" : "up", file);
            }
            const Place spot = lampPlace (box);
            const Place glow = spot.expanded (spot.getWidth() * 0.6f).withZeroOrigin();
            ok = save (drawn (glow.getWidth(), glow.getHeight(), [&] (juce::Graphics& g)
                       {
                           plain.drawLamp (g, glow.reduced (spot.getWidth() * 0.6f), true);
                       }), folder.getChildFile ("lamp_on.png")) && ok;
            xml.createNewChildElement ("lamp")->setAttribute ("on", "lamp_on.png");
        }
        {
            const Part& part = sample (Kind::Led);
            const Place box = part.place.withZeroOrigin();
            auto* e = xml.createNewChildElement ("led");
            for (int on = 0; on < 2; ++on)
            {
                const juce::String file = on == 1 ? "led_on.png" : "led_off.png";
                ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawLed (g, box, part, on == 1); }),
                           folder.getChildFile (file)) && ok;
                e->setAttribute (on == 1 ? "on" : "off", file);
            }
        }
        for (int positions = 2; positions <= 3; ++positions)
        {
            const Part& part = sample (Kind::Slide, positions);
            const Place box = part.place.withZeroOrigin();
            const juce::String file = "slide" + juce::String (positions) + ".png";
            ok = save (drawn (box.getWidth(), box.getHeight() * (float) positions, [&] (juce::Graphics& g)
                       {
                           for (int p = 0; p < positions; ++p)
                               plain.drawSlide (g, box.translated (0.0f, box.getHeight() * (float) p), part, p);
                       }), folder.getChildFile (file)) && ok;
            auto* e = xml.createNewChildElement ("slide");
            e->setAttribute ("positions", positions);
            e->setAttribute ("image", file);
        }
        {
            // the lever's handle alone: its own box, as drawLever places it
            const Part& part = sample (Kind::Lever);
            const Place box = part.place.withZeroOrigin();
            const Place handle (0.0f, 0.0f, box.getWidth() * 0.88f, box.getHeight() * 0.26f);
            ok = save (drawn (handle.getWidth(), handle.getHeight(), [&] (juce::Graphics& g)
                       {
                           const Place lever (-box.getWidth() * 0.06f, -(box.getHeight() - handle.getHeight()) * 0.5f, box.getWidth(), box.getHeight());
                           plain.drawLever (g, lever, part, 0.5f);
                       }), folder.getChildFile ("lever.png")) && ok;
            xml.createNewChildElement ("lever")->setAttribute ("image", "lever.png");
        }
        {
            // the display's window, unlit: the program writes its lines over it
            const Part& part = sample (Kind::Display);
            const Place box = part.place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawDisplay (g, box, part, {}, {}); }),
                       folder.getChildFile ("display.png")) && ok;
        }
        auto* display = xml.createNewChildElement ("display");
        display->setAttribute ("image", "display.png");
        display->setAttribute ("ground", colourText (juce::Colour (kDisplayGround)));
        display->setAttribute ("ink", colourText (juce::Colour (kDisplayInk)));

        // every part with its place: move, resize or hide any of them
        std::vector<skinlib::PartLine> lines;
        for (const auto& part : parts())
            lines.push_back ({ part.id, part.place, part.kind == Kind::Knob ? kSweepDegrees : 0.0f });
        skinlib::addPartLines (xml, lines);
        // the map of the parts: every part's place and name over the panel, for whoever draws
        constexpr float density = 2.0f;
        ok = save (skinlib::guide (plain.backdrop (density), (float) kWidth, (float) kHeight, density, lines, plain.panelFont (5.5f)),
                   folder.getChildFile ("guide.png")) && ok;
        ok = folder.getChildFile ("README.txt").replaceWithText (kSkinGuide) && ok;
        ok = folder.getChildFile ("PROMPT.txt").replaceWithText (kSkinPrompt) && ok;
        return xml.writeTo (folder.getChildFile ("skin.xml")) && ok;
    }
}
