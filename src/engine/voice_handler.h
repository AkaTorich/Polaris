// Polaris: Vital's voice handler with the voice card as its voice. From Vital, as it is: the keys held and the voice
// each plays, the sustain pedal, the wheels, a voice let go once its VCA has shut. Set here as the instrument's
// processor assigns its cards: 4, 6 or 8 voices (the cards fitted), taken in turn (round robin; a key struck again
// goes back to its voice); in UNISON one voice for the lowest key held, and that voice runs every card.
// The control board is the handler's global part: one LFO, one noise for all the cards.
#pragma once

#include "control_board.h"
#include "obx_voice.h"
#include "settings.h"
#include "vital/value.h"
#include "vital/voice_handler.h"

namespace polaris
{
    class PolarisVoiceHandler : public vital::VoiceHandler
    {
    public:
        PolarisVoiceHandler (std::shared_ptr<const Settings> settings, int voices);

        void init() override;

        // UNISON or not: how many voices and which key leads; once a block
        void apply (const Settings& settings);

        ControlBoard& board()                       { return *board_; }
        int voices() const                          { return voices_; }

    private:
        vital::cr::Value* control (float value);

        std::shared_ptr<const Settings> settings_;
        int voices_ = 8;
        ObxVoice* voice_ = nullptr;
        ControlBoard* board_ = nullptr;
        vital::cr::Value* polyphony_ = nullptr;
        vital::cr::Value* priority_ = nullptr;
    };
}
