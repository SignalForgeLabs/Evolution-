#pragma once
#include <array>
#include <cstdint>

namespace dsp {

enum class SeqDest : uint8_t {
    Off = 0,
    PitchAll,
    Osc12Pitch,
    Osc34Pitch,
    WavetablePos,
    FilterCutoff,
    FilterSplit,
    FilterRes,
    TunedFbFreq,
    TunedFbAmt,
    DelayTap1Time,
    DelayTap2Time,
    DelayTap3Time,
    DelayFeedback,
    DriveHack
};

struct SeqLane {
    std::array<float, 16> steps{}; // Normalized 0.0..1.0 (or semitone offset for pitch)
    std::array<bool, 16>  rests{}; // True = hold/skip step
    int     length  = 16;          // 1..16 (allows polymetric lanes, e.g., 16 vs 11 vs 7)
    SeqDest dest    = SeqDest::Off;
    float   depth   = 0.0f;        // -1.0 .. +1.0
    float   slew    = 0.01f;       // 0.001 (snappy) .. 0.2 (gliding)
    float   current = 0.0f;
};

struct StepSequencer4x16 {
    std::array<SeqLane, 4> lanes;
    double phase = 0.0;
    int    stepCounter = 0;

    void reset() noexcept {
        phase = 0.0;
        stepCounter = 0;
        for (auto& lane : lanes) lane.current = 0.0f;
    }

    // Call once per sample (or per control-rate block) with host BPM and division (e.g., 4.0 = 16th notes)
    inline void advance(double sampleRate, double bpm, double stepsPerBeat) noexcept {
        const double stepsPerSec = (bpm / 60.0) * stepsPerBeat;
        phase += stepsPerSec / sampleRate;

        if (phase >= 1.0) {
            phase -= 1.0;
            stepCounter++;
        }

        // Smooth each lane toward its active step value
        for (auto& lane : lanes) {
            if (lane.dest == SeqDest::Off || lane.length <= 0) continue;
            const std::size_t idx = static_cast<std::size_t>(stepCounter % lane.length);
            if (!lane.rests[idx]) {
                const float target = lane.steps[idx] * lane.depth;
                lane.current += lane.slew * (target - lane.current);
            }
        }
    }

    inline float getModValue(SeqDest targetDest) const noexcept {
        float sum = 0.0f;
        for (const auto& lane : lanes) {
            if (lane.dest == targetDest) sum += lane.current;
        }
        return sum;
    }
};

} // namespace dsp
