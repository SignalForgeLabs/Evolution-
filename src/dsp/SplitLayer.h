#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace sfal::dsp {

struct PartZoneConfig {
    bool  enabled        = true;
    bool  localControl   = true;  // true = play internal synth, false = external MIDI Out only
    int   keyLow         = 0;
    int   keyHigh        = 127;
    int   velLow         = 1;
    int   velHigh        = 127;
    int   transpose      = 0;     // -24 .. +24 semitones
    float level          = 0.85f; // 0.0 .. 1.0
    float pan            = 0.0f;  // -1.0 (L) .. +1.0 (R)
    int   midiChannel    = 0;     // 0 = Omni, 1..16 = specific MIDI In channel
    int   midiOutChannel = 0;     // 0 = Off,  1..16 = transmit on this MIDI Out channel
    bool  seqEnabled     = true;  // Gates this part's 4x16 sequencer independently

    inline bool matchesChannel(int ch) const noexcept {
        return enabled && (midiChannel == 0 || ch == midiChannel);
    }

    inline bool matchesNote(int note, int vel127, int ch) const noexcept {
        return matchesChannel(ch)
            && (note >= keyLow && note <= keyHigh)
            && (vel127 >= velLow && vel127 <= velHigh);
    }

    inline int applyTranspose(int note) const noexcept {
        return std::clamp(note + transpose, 0, 127);
    }

    // Constant-power pan law (-1..+1 -> equal-power L/R gains)
    inline void getPanGains(float& gainL, float& gainR) const noexcept {
        const float norm = (std::clamp(pan, -1.0f, 1.0f) + 1.0f) * 0.5f; // 0..1
        const float angle = norm * 1.57079632679f; // 0..pi/2
        gainL = std::cos(angle) * level;
        gainR = std::sin(angle) * level;
    }
};

struct SplitLayerMatrix {
    std::array<PartZoneConfig, 4> parts{};

    SplitLayerMatrix() {
        setFullLayer();
    }

    // All 4 parts full range with wide stereo pan offsets
    void setFullLayer() noexcept {
        const std::array<float, 4> pans { -0.45f, -0.15f, 0.15f, 0.45f };
        for (std::size_t i = 0; i < 4; ++i) {
            auto& pt = parts[i];
            pt.enabled        = true;
            pt.localControl   = true;
            pt.keyLow         = 0;
            pt.keyHigh        = 127;
            pt.velLow         = 1;
            pt.velHigh        = 127;
            pt.transpose      = 0;
            pt.level          = 0.85f;
            pt.pan            = pans[i];
            pt.midiChannel    = 0;
            pt.midiOutChannel = 0;
            pt.seqEnabled     = true;
        }
    }

    // Part A: bass/seq 0..59, Part B: optional LH layer 0..59,
    // Part C: RH pad/keys 60..127, Part D: RH velocity bell layer 60..127 (velLow = 90)
    void setSplitAtMiddleC() noexcept {
        parts[0] = { true, true, 0,  59,  1,  127, -12, 0.90f, -0.25f, 0, 0, true };
        parts[1] = { false,true, 0,  59,  1,  127,   0, 0.70f,  0.25f, 0, 0, true };
        parts[2] = { true, true, 60, 127, 1,  127,   0, 0.85f, -0.20f, 0, 0, true };
        parts[3] = { true, true, 60, 127, 90, 127,  12, 0.80f,  0.35f, 0, 0, true };
    }
};

} // namespace sfal::dsp
