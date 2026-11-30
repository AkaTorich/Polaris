#include "voice_handler.h"

namespace polaris
{
    PolarisVoiceHandler::PolarisVoiceHandler (std::shared_ptr<const Settings> settings, int voices)
        : vital::VoiceHandler (0, voices), settings_ (std::move (settings)), voices_ (voices)
    {
        voice_ = new ObxVoice (settings_);
        registerOutput (voice_->output (ObxVoice::kAudio));
    }

    vital::cr::Value* PolarisVoiceHandler::control (float value)
    {
        auto* made = new vital::cr::Value (value);
        addIdleMonoProcessor (made);
        return made;
    }

    void PolarisVoiceHandler::init()
    {
        polyphony_ = control ((float) voices_);
        priority_ = control ((float) kRoundRobin);
        plug (polyphony_, kPolyphony);
        plug (priority_, kVoicePriority);
        // a key taken over by another voice moves on from where the card was: the envelopes start from their
        // level, the key voltage glides on (the instrument has no kill)
        plug (control ((float) kSteal), kVoiceOverride);

        board_ = new ControlBoard (settings_);
        addGlobalProcessor (board_);

        voice_->plug (note(), ObxVoice::kNote);
        voice_->plug (retrigger(), ObxVoice::kTrigger);
        voice_->plug (pitch_wheel(), ObxVoice::kPitchWheel);
        voice_->plug (mod_wheel(), ObxVoice::kModWheel);
        voice_->plug (board_->output (ControlBoard::kNoise), ObxVoice::kNoise);
        voice_->plug (board_->output (ControlBoard::kFm), ObxVoice::kFm);
        voice_->plug (board_->output (ControlBoard::kPwm), ObxVoice::kPwm);
        voice_->plug (board_->output (ControlBoard::kTriangle), ObxVoice::kTriangle);
        voice_->plug (active_mask(), ObxVoice::kActive);
        voice_->plug (reset(), ObxVoice::kReset);
        addProcessor (voice_);

        // a released voice is let go once its VCA has shut
        setVoiceKiller (voice_->output (ObxVoice::kGain));

        vital::VoiceHandler::init();
    }

    void PolarisVoiceHandler::apply (const Settings& s)
    {
        const int polyphony = s.unison ? 1 : voices_;
        const VoicePriority priority = s.unison ? kLowest : kRoundRobin;
        polyphony_->set ((float) polyphony);
        priority_->set ((float) priority);
        // ... and to the handler itself at once: it reads these inputs only while a voice sounds, so a chord struck
        // right after UNISON was switched off found one voice and its keys took it from one another
        if (polyphony != this->polyphony())
            setPolyphony (polyphony);
        setVoicePriority (priority);
        setVoiceOverride (kSteal);
        setLegato (false);
    }
}
