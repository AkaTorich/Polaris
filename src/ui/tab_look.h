// Polaris: the colours of the window's tabs beside the panel (ARP, PRESETS) and of the strip that switches them:
// the dark of the instrument's case, the light lettering of its panel, amber for what is on.
#pragma once

#include "arpeggiator/arp_host.h"
#include "presetmenu/preset_host.h"

namespace polaris::ui::tab
{
    const juce::Colour kStrip (0xff151413), kPlate (0xff272523), kCell (0xff141312), kText (0xffeeebe6),
                       kValue (0xffd2cdc5), kActive (0xffe08a2c);

    // the same colours as the libraries' tabs take them
    inline arpeggiator::TabColours arpColours()     { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
    inline presetmenu::TabColours presetColours()   { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
}
