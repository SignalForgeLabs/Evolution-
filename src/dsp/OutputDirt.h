#pragma once

#include <algorithm>
#include <cmath>
#include "DspUtils.h"

namespace dsp {

struct OutputDirt {
    float holdL = 0.0f;
    float holdR = 0.0f;
    float phase = 0.0f;

    void reset() noexcept {
        holdL = holdR = 0.0f;
        phase = 0.0f;
    }

    struct Params {
        float decimate = 0.0f; // 0.0 (bypass) .. 1.0 (heavy sample-rate reduction)
        float hack     = 0.0f; // 0.0 (bypass) .. 1.0 (14-bit down to ~2-bit crush)
        float drive    = 1.0f; // 1.0 (clean)  .. 5.0 (heavy soft-clipped saturation)
    };

    inline StereoSample process(StereoSample in, const Params& p) noexcept {
        float L = in.L;
        float R = in.R;

        // 1. Sample-Rate Decimate (fractional phase accumulator for smooth LFO/Seq sweeps)
        if (p.decimate > 0.001f) {
            // Exponential curve: 0.0 -> 1.0 (full rate), 1.0 -> ~0.02 (1/50th sample rate)
            const float normRate = std::pow(0.02f, p.decimate);
            phase += normRate;
            if (phase >= 1.0f) {
                phase -= 1.0f;
                holdL = L;
                holdR = R;
            }
            L = holdL;
            R = holdR;
        } else {
            // Keep hold registers fresh so engaging decimate doesn't pop
            holdL = L;
            holdR = R;
            phase = 0.0f;
        }

        // 2. Output Hack (Bit-Depth Quantizer)
        if (p.hack > 0.001f) {
            // Maps 0..1 smoothly from 14 bits down to 2 bits
            const float bits   = 14.0f - (std::clamp(p.hack, 0.0f, 1.0f) * 12.0f);
            const float levels = std::pow(2.0f, bits - 1.0f);
            const float invLvl = 1.0f / levels;

            L = std::round(L * levels) * invLvl;
            R = std::round(R * levels) * invLvl;
        }

        // 3. Soft-Clipped Drive with gentle gain compensation
        if (p.drive > 1.001f) {
            const float comp = 1.0f / std::sqrt(p.drive);
            L = fastTanh(L * p.drive) * comp;
            R = fastTanh(R * p.drive) * comp;
        }

        return { L, R };
    }
};

} // namespace dsp
