// Polaris: the mother board (page 19). Every voice card's output goes through 150K into each end of its own 50K PAN
// pot, whose wiper is grounded; from each end 47K takes it to the LEFT and RIGHT buses, TL081s with 120K in their
// feedback. The wiper's place shares the voice between the buses: all the way to one side its other end is shorted
// to ground; in the middle each bus gets 0.71 of what a side gets alone (3 dB down). The buses then run through the
// output VCAs (VOLUME) to the jacks.
#pragma once

#include "parts.h"

namespace polaris::mother
{
    // A bus's volts for a volt of a voice whose pot end has `toWiper` ohms to the grounded wiper
    inline double busGain (double toWiper)
    {
        const double shunt = toWiper * parts::kPanBus / (toWiper + parts::kPanBus);     // the end, loaded by its 47K
        const double atEnd = shunt / (parts::kPanSeries + shunt);
        return atEnd / parts::kPanBus * parts::kBusFeedback;
    }

    // The two buses' gains for a PAN setting, 0 (left) ... 1 (right)
    inline void panGains (double pan, double& left, double& right)
    {
        left = busGain ((1.0 - pan) * parts::kPanPot);
        right = busGain (pan * parts::kPanPot);
    }
}
