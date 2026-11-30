#include "engine.h"

#include "calibration.h"
#include "parts.h"
#include "voice_handler.h"
#include "vital/decimator.h"

#include <algorithm>
#include <cmath>

namespace polaris
{
    namespace
    {
        // A bus's TL081 on +-15 V: straight up to 10 V, then running out of room towards 13.5 V
        float busRoom (float v)
        {
            const float size = std::abs (v);
            if (size <= 10.0f)
                return v;
            const float room = (float) cal::kOpAmpSwing - 10.0f;
            return std::copysign (10.0f + room * std::tanh ((size - 10.0f) / room), v);
        }

        // VOLUME: the pot's voltage through a 2N3905 and 47K sets the output CA3080s' bias (nothing below a junction)
        double volumeGain (double knob)
        {
            return std::fmax (0.0, cal::kDacTop * knob - parts::kVbe) / (cal::kDacTop - parts::kVbe);
        }
    }

    Engine::Engine()
        : settings_ (std::make_shared<Settings>())
    {
        decimator_ = std::make_unique<vital::Decimator> (3);
        build (settings_->voices);
        decimator_->init();
        prepare (sampleRate_);
    }

    Engine::~Engine() = default;

    void Engine::build (int voices)
    {
        handler_ = std::make_unique<PolarisVoiceHandler> (settings_, voices);
        handler_->init();
        decimator_->plug (handler_->output (0), vital::Decimator::kAudio);
        handler_->setOversampleAmount (oversample_);
        handler_->setSampleRate ((int) std::lround (sampleRate_));
        handler_->apply (*settings_);
        sentCount_.fill (0);
        quietBlocks_ = kQuietBlocks;
        applySustain();
    }

    int Engine::oversampleFor (double sampleRate, bool high)
    {
        int oversample = 1;
        while (sampleRate * oversample < line::kVoiceRate && oversample < 8)
            oversample *= 2;
        return high ? std::min (8, oversample * 2) : oversample;
    }

    void Engine::prepare (double sampleRate, int oversample)
    {
        sampleRate_ = sampleRate;
        oversample_ = oversample > 0 ? std::min (8, oversample) : oversampleFor (sampleRate, false);
        const int rate = (int) std::lround (sampleRate);
        handler_->setOversampleAmount (oversample_);
        handler_->setSampleRate (rate);
        decimator_->setSampleRate (rate);
        handler_->allSoundsOff();
        handler_->apply (*settings_);
        sentCount_.fill (0);
        quietBlocks_ = kQuietBlocks;
    }

    void Engine::setSettings (const Settings& incoming)
    {
        const int voices = incoming.voices <= 4 ? 4 : (incoming.voices <= 6 ? 6 : 8);
        *settings_ = incoming;
        settings_->voices = voices;
        settings_->autoTune = autoTune_;
        if (voices != handler_->voices())
            build (voices);

        // CHORD first: it takes the chord that HOLD keeps sounding, then HOLD may let go
        if (settings_->chord && ! chording_)
            keepChord (0);
        else if (! settings_->chord && chording_)
        {
            chording_ = false;
            releaseSent (0);
        }
        if (settings_->hold != holding_)
        {
            holding_ = settings_->hold;
            applySustain();
        }
        handler_->apply (*settings_);
    }

    void Engine::applySustain()
    {
        if (pedal_ || holding_)
            handler_->sustainOnRange (0, vital::kNumMidiChannels - 1);
        else
        {
            handler_->sustainOffRange (0, 0, vital::kNumMidiChannels - 1);
            sustained_.fill (false);
        }
    }

    void Engine::keepChord (int sample)
    {
        // what sounds now, held by keys or kept by HOLD, is the chord; it falls silent until a key plays it
        std::array<bool, 128> sounding = sustained_;
        for (int key = 0; key < 128; ++key)
            for (int n = 0; n < sentCount_[(size_t) key]; ++n)
                sounding[(size_t) sent_[(size_t) key][(size_t) n]] = true;
        chordCount_ = 0;
        for (int note = 0; note < 128 && chordCount_ < kMaxChord; ++note)
            if (sounding[(size_t) note])
                chord_[(size_t) chordCount_++] = note;
        if (chordCount_ == 0)
            chord_[(size_t) chordCount_++] = key::kLowestKey;
        chording_ = true;
        handler_->allNotesOff (sample);
        sentCount_.fill (0);
        sustained_.fill (false);
    }

    void Engine::releaseSent (int sample)
    {
        for (int key = 0; key < 128; ++key)
        {
            for (int n = 0; n < sentCount_[(size_t) key]; ++n)
                handler_->noteOff (sent_[(size_t) key][(size_t) n], 0.5f, sample, 0);
            sentCount_[(size_t) key] = 0;
        }
    }

    void Engine::noteOn (int note, float velocity, int sample)
    {
        if (note < 0 || note > 127)
            return;
        auto& sent = sent_[(size_t) note];
        auto& count = sentCount_[(size_t) note];
        for (int n = 0; n < count; ++n)                 // the key struck again: what it sounded first lets go
            handler_->noteOff (sent[(size_t) n], 0.5f, sample, 0);
        count = 0;
        if (chording_)
        {
            // the chord kept, moved by as far as the key is above the keyboard's lowest
            for (int c = 0; c < chordCount_; ++c)
            {
                const int played = chord_[(size_t) c] + note - key::kLowestKey;
                if (played >= 0 && played <= 127)
                    sent[(size_t) count++] = played;
            }
        }
        else
        {
            const int played = note + 12 * (settings_->transpose - 1);
            if (played >= 0 && played <= 127)
                sent[(size_t) count++] = played;
        }
        for (int n = 0; n < count; ++n)
            handler_->noteOn (sent[(size_t) n], velocity, sample, 0);
    }

    void Engine::noteOff (int note, int sample)
    {
        if (note < 0 || note > 127)
            return;
        auto& count = sentCount_[(size_t) note];
        for (int n = 0; n < count; ++n)
        {
            const int played = sent_[(size_t) note][(size_t) n];
            handler_->noteOff (played, 0.5f, sample, 0);
            if (pedal_ || holding_)
                sustained_[(size_t) played] = true;
        }
        count = 0;
    }

    void Engine::allNotesOff (int sample)
    {
        handler_->allNotesOff (sample);
        sentCount_.fill (0);
        sustained_.fill (false);
    }

    void Engine::pitchWheel (float value)                    { handler_->setZonedPitchWheel (value, 0, vital::kNumMidiChannels - 1); }
    void Engine::modWheel (float value)                      { handler_->setModWheelAllChannels (value); }

    void Engine::sustain (bool down, int sample)
    {
        pedal_ = down;
        if (pedal_ || holding_)
            handler_->sustainOnRange (0, vital::kNumMidiChannels - 1);
        else
        {
            handler_->sustainOffRange (sample, 0, vital::kNumMidiChannels - 1);
            sustained_.fill (false);
        }
    }

    void Engine::autoTune()
    {
        settings_->autoTune = ++autoTune_;
        muteSamples_ = (int) std::lround (cal::kAutoTuneSeconds * sampleRate_);
    }

    int Engine::activeVoices() const
    {
        return handler_->getNumActiveVoices();
    }

    void Engine::render (float* left, float* right, int numSamples)
    {
        numSamples = std::clamp (numSamples, 0, kMaxBlock);
        if (numSamples == 0)
            return;

        const double target = muteSamples_ > 0 ? 0.0 : volumeGain (settings_->volume);
        muteSamples_ = std::max (0, muteSamples_ - numSamples);

        if (handler_->getNumActiveVoices() == 0 && quietBlocks_ >= kQuietBlocks)
        {
            // nothing sounds and the tail has run out: nothing is computed, the LFO only moves on
            std::fill (left, left + numSamples, 0.0f);
            std::fill (right, right + numSamples, 0.0f);
            handler_->board().advance ((double) numSamples / sampleRate_);
            gain_ = target;
            return;
        }

        handler_->process (numSamples * oversample_);
        // the LEFT and RIGHT buses' op-amps run out of room before the output VCAs
        vital::poly_float* bus = handler_->output (0)->buffer;
        for (int i = 0; i < numSamples * oversample_; ++i)
            bus[i] = vital::poly_float (busRoom (bus[i][0]), busRoom (bus[i][1]), 0.0f, 0.0f);
        decimator_->process (numSamples);

        const vital::poly_float* audio = decimator_->output()->buffer;
        const double smoothing = 1.0 - std::exp (-1.0 / (0.01 * sampleRate_));
        for (int i = 0; i < numSamples; ++i)
        {
            gain_ += (target - gain_) * smoothing;
            const double scale = gain_ / line::kBusVoltsAtFullScale;
            left[i] = (float) (audio[i][0] * scale);
            right[i] = (float) (audio[i][1] * scale);
        }

        quietBlocks_ = handler_->getNumActiveVoices() == 0 ? quietBlocks_ + 1 : 0;
    }
}
