#pragma once

#include "DspUtils.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace dsp {

enum class AnalogWave : uint8_t {
    Saw = 0,
    Tri,
    SawTri,
    Pulse
};

// PolyBLEP band-limited virtual analog oscillator
struct PolyBLEPOscillator {
    float phase = 0.0f;
    float triState = 0.0f;
    float sampleRate = 96000.0f;

    void setSampleRate(float sr) noexcept { sampleRate = std::max(sr, 1.0f); }

    void reset(float initialPhase = 0.0f) noexcept {
        phase = initialPhase;
        triState = 0.0f;
    }

    static inline float polyBLEP(float t, float dt) noexcept {
        if (t < dt) {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt) {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    inline float process(float freqHz, AnalogWave wave, float pulseWidth01) noexcept {
        const float dt = std::clamp(freqHz / sampleRate, 0.0f, 0.49f);
        const float pw = std::clamp(pulseWidth01, 0.05f, 0.95f);

        float out = 0.0f;

        if (wave == AnalogWave::Saw) {
            float saw = 2.0f * phase - 1.0f;
            saw -= polyBLEP(phase, dt);
            out = saw;
        } else if (wave == AnalogWave::Pulse) {
            float pulse = (phase < pw) ? 1.0f : -1.0f;
            pulse += polyBLEP(phase, dt);
            pulse -= polyBLEP(std::fmod(phase + (1.0f - pw), 1.0f), dt);
            out = pulse;
        } else if (wave == AnalogWave::Tri) {
            // Band-limited square integrated with leaky integrator
            float sq = (phase < 0.5f) ? 1.0f : -1.0f;
            sq += polyBLEP(phase, dt);
            sq -= polyBLEP(std::fmod(phase + 0.5f, 1.0f), dt);
            triState = dt * sq + (1.0f - dt) * triState;
            out = std::clamp(triState * 3.8f, -1.0f, 1.0f);
        } else {
            // Saw + Tri hybrid (classic CEM/Evolver character)
            float saw = 2.0f * phase - 1.0f;
            saw -= polyBLEP(phase, dt);
            float tri = 2.0f * std::fabs(2.0f * phase - 1.0f) - 1.0f;
            out = 0.55f * saw + 0.45f * tri;
        }

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }
};

struct ProphetVSWavetables {
    static constexpr size_t kNumTables = 32;
    static constexpr size_t kTableSize = 128; // Authentic Prophet-VS / Evolver resolution
    static constexpr float  kTwoPi     = 6.28318530718f;

    std::array<std::array<float, kTableSize>, kNumTables> tables{};

    static constexpr std::array<std::string_view, kNumTables> kTableNames = {
        // 0-7: Classic Digital & Organ
        "01 Pure Sine",      "02 Bright Saw",     "03 Hollow Square",  "04 Thin Pulse",
        "05 Drawbar 888",    "06 Jazz Organ",     "07 Pipe Organ",     "08 Sub Octave",
        // 8-15: Bells, Glass & Inharmonic
        "09 VS Bell 1",      "10 Tubular Bell",   "11 Glass Harp",     "12 Ice Chime",
        "13 FM Tine EP",     "14 Crystal Pad",    "15 Metallic Gong",  "16 Music Box",
        // 16-23: Vocal Formants & Choirs
        "17 Vocal Ah",       "18 Vocal Ee",       "19 Vocal Oo",       "20 Vocal Oh",
        "21 Choir Pad",      "22 Nasal Vox",      "23 Throat Buzz",    "24 Airy Soprano",
        // 24-31: Gritty Digital, Reeds & Harsh
        "25 Reedy Clav",     "26 Brass Buzz",     "27 Nasal Oboe",     "28 Sync Lead",
        "29 Bit Fold",       "30 Harsh Aliased",  "31 Digital Grit",   "32 Noise Harmonics"
    };

    void generateAll() noexcept {
        for (auto& t : tables) t.fill(0.0f);

        // --- 0-7: Classic Digital & Organ ---
        addHarmonic(0, 1, 1.0f); // Pure Sine

        for (int h = 1; h <= 32; ++h) addHarmonic(1, h, 1.0f / static_cast<float>(h)); // Bright Saw
        for (int h = 1; h <= 31; h += 2) addHarmonic(2, h, 1.0f / static_cast<float>(h)); // Hollow Square
        for (int h = 1; h <= 32; ++h) addHarmonic(3, h, std::sin(static_cast<float>(h) * 0.45f) / static_cast<float>(h)); // Thin Pulse

        // Drawbar 888 (16', 8', 5-1/3')
        addHarmonic(4, 1, 1.0f); addHarmonic(4, 2, 0.9f); addHarmonic(4, 3, 0.85f);
        // Jazz Organ (percussive 2nd/3rd/4th/8th)
        addHarmonic(5, 1, 1.0f); addHarmonic(5, 2, 0.7f); addHarmonic(5, 3, 0.8f);
        addHarmonic(5, 4, 0.5f); addHarmonic(5, 6, 0.4f); addHarmonic(5, 8, 0.35f);
        // Pipe Organ
        for (int h : {1, 2, 3, 4, 6, 8, 12, 16}) addHarmonic(6, h, 1.0f / std::sqrt(static_cast<float>(h)));
        // Sub Octave
        addHarmonic(7, 1, 1.0f); addHarmonic(7, 2, 0.65f); addHarmonic(7, 4, 0.3f);

        // --- 8-15: Bells, Glass & Inharmonic ---
        // VS Bell 1 (classic glassy odd + high clusters)
        addHarmonic(8, 1, 1.0f); addHarmonic(8, 3, 0.5f); addHarmonic(8, 7, 0.45f);
        addHarmonic(8, 11, 0.35f); addHarmonic(8, 15, 0.25f);
        // Tubular Bell
        addHarmonic(9, 1, 0.9f); addHarmonic(9, 2, 0.4f); addHarmonic(9, 5, 0.6f);
        addHarmonic(9, 9, 0.4f); addHarmonic(9, 13, 0.3f); addHarmonic(9, 19, 0.2f);
        // Glass Harp
        addHarmonic(10, 1, 1.0f); addHarmonic(10, 4, 0.35f); addHarmonic(10, 9, 0.3f); addHarmonic(10, 16, 0.2f);
        // Ice Chime
        addHarmonic(11, 1, 0.6f); addHarmonic(11, 6, 0.5f); addHarmonic(11, 11, 0.55f);
        addHarmonic(11, 17, 0.45f); addHarmonic(11, 23, 0.3f);
        // FM Tine EP (1:14-ish ratio character)
        addHarmonic(12, 1, 1.0f); addHarmonic(12, 2, 0.3f); addHarmonic(12, 13, 0.25f);
        addHarmonic(12, 14, 0.4f); addHarmonic(12, 15, 0.25f);
        // Crystal Pad
        addHarmonic(13, 1, 0.8f); addHarmonic(13, 3, 0.4f); addHarmonic(13, 8, 0.35f);
        addHarmonic(13, 12, 0.3f); addHarmonic(13, 20, 0.25f);
        // Metallic Gong (dense high-order cluster)
        for (int h : {1, 5, 7, 10, 13, 18, 21, 27, 31}) addHarmonic(14, h, 0.45f, static_cast<float>(h) * 0.7f);
        // Music Box
        addHarmonic(15, 1, 1.0f); addHarmonic(15, 5, 0.35f); addHarmonic(15, 10, 0.25f); addHarmonic(15, 22, 0.2f);

        // --- 16-23: Vocal Formants & Choirs ---
        addFormant(16, 4.0f, 1.5f, 1.0f); addFormant(16, 11.0f, 2.2f, 0.7f); // Vocal Ah
        addFormant(17, 2.0f, 1.0f, 1.0f); addFormant(17, 16.0f, 2.5f, 0.8f); // Vocal Ee
        addFormant(18, 2.0f, 1.2f, 1.0f); addFormant(18, 6.0f,  1.5f, 0.4f); // Vocal Oo
        addFormant(19, 3.5f, 1.3f, 1.0f); addFormant(19, 8.0f,  1.8f, 0.6f); // Vocal Oh
        addFormant(20, 3.0f, 1.5f, 1.0f); addFormant(20, 9.0f,  2.0f, 0.6f); addFormant(20, 18.0f, 3.0f, 0.4f); // Choir Pad
        addFormant(21, 5.0f, 1.2f, 0.8f); addFormant(21, 14.0f, 1.8f, 1.0f); // Nasal Vox
        addFormant(22, 6.0f, 2.0f, 0.9f); addFormant(22, 13.0f, 2.0f, 0.8f); addFormant(22, 24.0f, 3.0f, 0.6f); // Throat Buzz
        addFormant(23, 2.0f, 1.0f, 0.9f); addFormant(23, 12.0f, 2.0f, 0.6f); addFormant(23, 26.0f, 3.5f, 0.5f); // Airy Soprano

        // --- 24-31: Gritty Digital, Reeds & Harsh ---
        // Reedy Clav
        for (int h = 1; h <= 24; ++h) addHarmonic(24, h, (h % 3 == 0 ? 0.1f : 0.8f / std::sqrt(static_cast<float>(h))));
        // Brass Buzz
        for (int h = 1; h <= 20; ++h) addHarmonic(25, h, (h < 6 ? 0.9f : 1.5f / static_cast<float>(h)));
        // Nasal Oboe
        for (int h = 2; h <= 18; ++h) addHarmonic(26, h, std::exp(-0.18f * static_cast<float>(std::abs(h - 7))));
        // Sync Lead (simulated hard-sync harmonic sweep)
        for (size_t i = 0; i < kTableSize; ++i) {
            const float p = static_cast<float>(i) / static_cast<float>(kTableSize);
            const float slave = std::fmod(p * 3.35f, 1.0f);
            tables[27][i] = (2.0f * slave - 1.0f) * (1.0f - 0.3f * p);
        }
        // Bit Fold (wavefolded sine)
        for (size_t i = 0; i < kTableSize; ++i) {
            const float p = static_cast<float>(i) / static_cast<float>(kTableSize);
            tables[28][i] = std::sin(3.5f * std::sin(kTwoPi * p));
        }
        // Harsh Aliased (high-order odd/even clash)
        for (int h = 7; h <= 31; h += 3) addHarmonic(29, h, 0.6f, static_cast<float>(h) * 1.1f);
        addHarmonic(29, 1, 0.7f);
        // Digital Grit (stepped 4-bit-ish staircase over saw)
        for (size_t i = 0; i < kTableSize; ++i) {
            const float p = static_cast<float>(i) / static_cast<float>(kTableSize);
            const float raw = std::sin(kTwoPi * p) + 0.5f * std::sin(kTwoPi * 3.0f * p);
            tables[30][i] = std::round(raw * 6.0f) / 6.0f;
        }
        // Noise Harmonics (deterministic pseudo-random harmonic spectrum)
        uint32_t seed = 0x5FA11234u;
        for (int h = 1; h <= 32; ++h) {
            seed = seed * 1664525u + 1013904223u;
            const float amp = static_cast<float>((seed >> 16) & 0xFFFFu) / 65535.0f;
            seed = seed * 1664525u + 1013904223u;
            const float ph  = (static_cast<float>((seed >> 16) & 0xFFFFu) / 65535.0f) * kTwoPi;
            addHarmonic(31, h, amp / std::sqrt(static_cast<float>(h)), ph);
        }

        // Normalize every table to full scale, remove DC, and quantize to signed 12-bit
        for (auto& wave : tables) {
            finalize12Bit(wave);
        }
    }

    // Lock-free linear-interpolated read (phase01 in [0.0, 1.0))
    inline float read(int tableIdx, float phase01) const noexcept {
        const auto& wave = tables[static_cast<size_t>(std::clamp(tableIdx, 0, static_cast<int>(kNumTables) - 1))];
        const float wrapped = std::fmod(phase01 + 10.0f, 1.0f);
        const float pos = wrapped * static_cast<float>(kTableSize);
        const size_t i0 = static_cast<size_t>(pos) & (kTableSize - 1);
        const size_t i1 = (i0 + 1) & (kTableSize - 1);
        const float frac = pos - std::floor(pos);
        return wave[i0] + frac * (wave[i1] - wave[i0]);
    }

private:
    void addHarmonic(size_t idx, int harmonic, float amp, float phaseOffset = 0.0f) noexcept {
        auto& wave = tables[idx];
        for (size_t i = 0; i < kTableSize; ++i) {
            const float p = static_cast<float>(i) / static_cast<float>(kTableSize);
            wave[i] += amp * std::sin(kTwoPi * static_cast<float>(harmonic) * p + phaseOffset);
        }
    }

    void addFormant(size_t idx, float centerHarmonic, float bandwidth, float amp) noexcept {
        for (int h = 1; h <= 32; ++h) {
            const float dist = (static_cast<float>(h) - centerHarmonic) / bandwidth;
            const float gain = amp * std::exp(-0.5f * dist * dist);
            if (gain > 0.01f) addHarmonic(idx, h, gain);
        }
    }

    static void finalize12Bit(std::array<float, kTableSize>& wave) noexcept {
        // 1. Remove DC offset
        float mean = 0.0f;
        for (float s : wave) mean += s;
        mean /= static_cast<float>(kTableSize);
        for (float& s : wave) s -= mean;

        // 2. Peak normalize to [-1.0, 1.0]
        float peak = 0.0f;
        for (float s : wave) peak = std::max(peak, std::abs(s));
        if (peak > 1e-6f) {
            const float inv = 1.0f / peak;
            for (float& s : wave) s *= inv;
        }

        // 3. Quantize to signed 12-bit (-2047 .. +2047)
        for (float& s : wave) {
            s = std::round(std::clamp(s, -1.0f, 1.0f) * 2047.0f) / 2047.0f;
        }
    }
};

// 12-bit digital wavetable oscillator with lock-free ProphetVSWavetables read & FM input
struct DigitalWavetableOsc {
    float phase = 0.0f;
    float sampleRate = 96000.0f;

    void setSampleRate(float sr) noexcept { sampleRate = std::max(sr, 1.0f); }

    void reset(float initialPhase = 0.0f) noexcept { phase = initialPhase; }

    inline float process(const ProphetVSWavetables& bank, float freqHz, int tableIndex,
                         float fmMod = 0.0f, float tableMorph01 = 0.0f) noexcept {
        const float dt = std::clamp(freqHz / sampleRate, 0.0f, 0.49f);
        const float modPhase = std::fmod(phase + fmMod + 10.0f, 1.0f);

        float out = 0.0f;
        if (tableMorph01 > 0.001f) {
            const float a = bank.read(tableIndex, modPhase);
            const float b = bank.read((tableIndex + 1) % static_cast<int>(ProphetVSWavetables::kNumTables), modPhase);
            out = a + tableMorph01 * (b - a);
        } else {
            out = bank.read(tableIndex, modPhase);
        }

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }
};

} // namespace dsp
