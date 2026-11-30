// Polaris: a look made of pictures (the way of Lyserginum, Wanderer and Expanse). A skin is a folder in
// Documents\Polaris\Skins with a skin.xml and PNG files. It is modular: the window is a list of parts (layout.h), and
// the skin may give every part, by its name, a place of its own, a size, pictures of its own, or hide it. So a skin
// can keep the built-in arrangement and only redraw it, or lay the whole instrument out anew. Draw the pictures in
// any program (or have them drawn), put them in the folder, choose the skin in the display's menu. "Export Skin"
// there writes the built-in look as such a folder, with every part listed, to start from. While a skin is on, the
// window reads its folder again whenever a file in it changes.
//
// skin.xml:
//   <skin name="My skin" width="1560" height="560">      the panel's size in the skin's own units; every place
//                                                         below is in these units, pictures may be larger
//     <panel image="panel.png"/>                          the panel without its moving parts
//   Pictures for a kind of part (each may be left out: the built-in drawing is used):
//     <knob image="knob.png" frames="1"/>                 the knobs. frames="1": one picture, pointing straight up,
//                                                         turned by the program; more: a strip of frames, top to
//                                                         bottom, from the knob's left end to its right end
//     <button up="button_up.png" down="button_down.png"/> every square button: its cap with the lamp dark (the
//                                                         arrows beside the display too; the program draws the arrow)
//     <lamp on="lamp_on.png"/>                            a button's lamp lit, laid over the cap's lamp
//     <led off="led_off.png" on="led_on.png"/>            OSC 2 DETUNE's lamp
//     <slide positions="3" image="slide3.png"/>           a slide switch: a strip of frames, top to bottom, its
//     <slide positions="2" image="slide2.png"/>           handle from the left position to the right one
//     <lever image="lever.png"/>                          a lever's handle; the program moves it along its slot
//     <display image="display.png" ground="#170504" ink="#ff3a24"/>
//                                                         the display: its window, unlit (the program writes its
//                                                         lines over it in the ink's colour); without a picture the
//                                                         window is drawn in the ground's colour
//   Any part, by its name (the names: Export Skin lists them all):
//     <part id="vcf_freq" x= y= w= h=                     its centre and size
//           sweep="300"                                   a knob's turn, degrees
//           image="" frames=""                            a knob's, switch's or lever's own picture
//           up="" down="" off="" on=""                    a button's or the lamp's own pictures
//           hidden="1"/>                                  the part is not shown
//   </skin>
// Anything left out keeps the built-in look's place or drawing.
// Reading the folder, the parts' looks and the pieces of a template are Code\Libraries\SkinLibrary's, the same for every
// synth of the line; what kinds of parts there are and their pictures are Polaris's own, here.
#pragma once

#include "layout.h"

#include "skinlib/skin_file.h"

namespace polaris::ui
{
    class Art;

    // the built-in display's colours: a dark red ground, red segments
    constexpr juce::uint32 kDisplayGround = 0xff170504, kDisplayInk = 0xffff3a24;

    using Picture = skinlib::Picture;
    using PartLook = skinlib::PartLook;             // what a skin says about one part

    // A skin as read: the library's (its name, folder, size, panel, the parts' looks) and the pictures of Polaris's
    // kinds of parts
    struct Skin : skinlib::SkinFile
    {
        Picture knob, slide2, slide3, lever;
        juce::Image buttonUp, buttonDown, lampOn, ledOff, ledOn, display;
        juce::Colour displayGround { kDisplayGround }, displayInk { kDisplayInk };

        using skinlib::SkinFile::lookOf;
        const PartLook* lookOf (const Part& part) const     { return lookOf (juce::String (part.id)); }
        // The picture a knob or slide switch is drawn with (null: the built-in drawing)
        const Picture* pictureFor (const Part& part) const;

        // Reads a skin folder; null when it has no readable skin.xml
        static std::unique_ptr<Skin> load (const juce::File& folder);

        static juce::File skinsFolder();            // Documents\Polaris\Skins
        static juce::StringArray available();       // the folders there that hold a skin.xml
        // Changes when a file of the skin is written again: the window then reads the skin anew
        static juce::int64 stampOf (const juce::File& folder)   { return skinlib::stampOf (folder); }
    };

    // Writes the built-in look as a skin folder: every picture and a skin.xml with every part
    bool exportSkin (const juce::File& folder);
}
