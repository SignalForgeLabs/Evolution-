#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace dsp {

enum class LfoShape : uint8_t { Triangle = 0, Saw, RevSaw, Square, SampleHold };

enum class ModSource : uint8_t {
    Off = 0, Lfo1, Lfo2, Lfo3, Lfo4,
    FltEnv, VcaEnv, Velocity, ModWheel, Aftertouch, Keytrack,
    kCount
};

enum class ModDest : uint8_t {
    Off = 0, PitchAll, Osc12Pitch, Osc34Pitch, Osc12PW, Osc3FM, Osc3Ring,
    FilterCutoff, FilterSplit, FilterRes,
    TunedFbFreq, TunedFbAmt,
    DelayTap1, DelayTap2, DelayTap3, DelayFb,
    DirtDecimate, DirtHack, DirtDrive, VcaLevel,
    kCount
};

struct LfoParams {
    LfoShape shape     = LfoShape::Triangle;
    float    rateHz    = 1.5f;   // Free-run Hz
    bool     tempoSync = false;
    float    syncDiv   = 1.0f;   // Cycles per beat (e.g., 0.25 = 1 bar, 1.0 = quarter)
    bool     keySync   = true;
    float    amount    = 0.0f;   // Direct-route amount (-1..+1)
    ModDest  dest      = ModDest::Off;
};

struct ModSlot {
    ModSource source = ModSource::Off;
    ModDest   dest   = ModDest::Off;
    float     amount = 0.0f; // -1.0 .. +1.0
};

struct SimpleLfo {
    float phase = 0.0f;
    float shVal = 0.0f;
    uint32_t rng = 0x1337BEEFu;

    void reset(uint32_t seed = 0x1337BEEFu) noexcept {
        phase = 0.0f;
        rng = seed;
    }

    inline float process(float sr, double hostBpm, const LfoParams& p) noexcept {
        const float hz = p.tempoSync ? static_cast<float>((hostBpm / 60.0) * p.syncDiv) : p.rateHz;
        const float dt = std::clamp(hz / std::max(sr, 1.0f), 0.0f, 0.45f);
        phase += dt;
        if (phase >= 1.0f) {
            phase -= std::floor(phase);
            rng = rng * 1664525u + 1013904223u;
            shVal = (static_cast<float>((rng >> 16) & 0xFFFFu) / 32767.5f) - 1.0f;
        }

        switch (p.shape) {
            case LfoShape::Triangle:   return 1.0f - 4.0f * std::fabs(phase - 0.5f);
            case LfoShape::Saw:        return 2.0f * phase - 1.0f;
            case LfoShape::RevSaw:     return 1.0f - 2.0f * phase;
            case LfoShape::Square:     return (phase < 0.5f) ? 1.0f : -1.0f;
            case LfoShape::SampleHold: return shVal;
        }
        return 0.0f;
    }
};

struct VoiceModEngine {
    std::array<SimpleLfo, 4> lfos;
    std::array<float, static_cast<std::size_t>(ModDest::kCount)> destValues{};

    void noteOn(const std::array<LfoParams, 4>& lfoParams, uint32_t seed) noexcept {
        for (std::size_t i = 0; i < 4; ++i) {
            if (lfoParams[i].keySync)
                lfos[i].reset(seed + static_cast<uint32_t>(i * 97u));
        }
    }

    void reset() noexcept {
        for (std::size_t i = 0; i < 4; ++i)
            lfos[i].reset(0x1337BEEFu + static_cast<uint32_t>(i * 97u));
        destValues.fill(0.0f);
    }

    inline void evaluate(float sr, double hostBpm,
                         const std::array<LfoParams, 4>& lfoParams,
                         const std::array<ModSlot, 8>& slots,
                         float fltEnv, float vcaEnv, float velocity,
                         float modWheel, float aftertouch, float keytrack) noexcept {
        std::array<float, static_cast<std::size_t>(ModSource::kCount)> src{};
        src[static_cast<std::size_t>(ModSource::Lfo1)]       = lfos[0].process(sr, hostBpm, lfoParams[0]);
        src[static_cast<std::size_t>(ModSource::Lfo2)]       = lfos[1].process(sr, hostBpm, lfoParams[1]);
        src[static_cast<std::size_t>(ModSource::Lfo3)]       = lfos[2].process(sr, hostBpm, lfoParams[2]);
        src[static_cast<std::size_t>(ModSource::Lfo4)]       = lfos[3].process(sr, hostBpm, lfoParams[3]);
        src[static_cast<std::size_t>(ModSource::FltEnv)]     = fltEnv;
        src[static_cast<std::size_t>(ModSource::VcaEnv)]     = vcaEnv;
        src[static_cast<std::size_t>(ModSource::Velocity)]   = velocity;
        src[static_cast<std::size_t>(ModSource::ModWheel)]   = modWheel;
        src[static_cast<std::size_t>(ModSource::Aftertouch)] = aftertouch;
        src[static_cast<std::size_t>(ModSource::Keytrack)]   = keytrack;

        destValues.fill(0.0f);

        // Optional direct LFO -> dest routing
        for (std::size_t i = 0; i < 4; ++i) {
            if (lfoParams[i].dest != ModDest::Off && std::fabs(lfoParams[i].amount) > 0.0001f) {
                destValues[static_cast<std::size_t>(lfoParams[i].dest)] +=
                    src[static_cast<std::size_t>(ModSource::Lfo1) + i] * lfoParams[i].amount;
            }
        }

        // 8-slot Mod Matrix
        for (const auto& slot : slots) {
            if (slot.source == ModSource::Off || slot.dest == ModDest::Off || std::fabs(slot.amount) < 0.0001f)
                continue;
            destValues[static_cast<std::size_t>(slot.dest)] +=
                src[static_cast<std::size_t>(slot.source)] * slot.amount;
        }
    }

    inline float get(ModDest d) const noexcept {
        return destValues[static_cast<std::size_t>(d)];
    }
};

} // namespace dsp
