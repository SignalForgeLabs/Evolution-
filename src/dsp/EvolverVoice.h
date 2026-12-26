#pragma once

#include "DspUtils.h"
#include "ModMatrix.h"
#include "MultiTapPingPongDelay.h"
#include "Oscillators.h"
#include "OutputDirt.h"
#include "StepSequencer4x16.h"
#include "StereoCurtisFilter.h"

#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace dsp {

// Lightweight real-time ADSR envelope
struct SimpleADSR {
    enum class Stage : uint8_t { Idle = 0, Attack, Decay, Sustain, Release };

    Stage stage = Stage::Idle;
    float level = 0.0f;
    float sampleRate = 48000.0f;

    float attackSec  = 0.01f;
    float decaySec   = 0.25f;
    float sustainLvl = 0.7f;
    float releaseSec = 0.35f;

    void setSampleRate(float sr) noexcept { sampleRate = std::max(sr, 1.0f); }

    void setParams(float a, float d, float s, float r) noexcept {
        attackSec  = std::max(a, 0.001f);
        decaySec   = std::max(d, 0.002f);
        sustainLvl = std::clamp(s, 0.0f, 1.0f);
        releaseSec = std::max(r, 0.003f);
    }

    void noteOn() noexcept { stage = Stage::Attack; }

    void noteOff() noexcept {
        if (stage != Stage::Idle)
            stage = Stage::Release;
    }

    void reset() noexcept {
        stage = Stage::Idle;
        level = 0.0f;
    }

    bool isActive() const noexcept { return stage != Stage::Idle; }

    inline float process() noexcept {
        switch (stage) {
            case Stage::Idle:
                return 0.0f;
            case Stage::Attack: {
                const float inc = 1.0f / (attackSec * sampleRate);
                level += inc;
                if (level >= 1.0f) {
                    level = 1.0f;
                    stage = Stage::Decay;
                }
                return level;
            }
            case Stage::Decay: {
                const float coeff = 1.0f - std::exp(-5.0f / (decaySec * sampleRate));
                level += coeff * (sustainLvl - level);
                if (std::fabs(level - sustainLvl) < 0.0005f) {
                    level = sustainLvl;
                    stage = Stage::Sustain;
                }
                return level;
            }
            case Stage::Sustain:
                level = sustainLvl;
                return level;
            case Stage::Release: {
                const float coeff = 1.0f - std::exp(-5.0f / (releaseSec * sampleRate));
                level += coeff * (0.0f - level);
                if (level < 0.0005f) {
                    level = 0.0f;
                    stage = Stage::Idle;
                }
                return level;
            }
        }
        return 0.0f;
    }
};

// Snapshot of all voice parameters (copied once per audio block in PluginProcessor)
struct EvolverVoiceParams {
    // Global
    float masterGain = 0.5f;
    float glideTime  = 0.0f;
    float analogSlop = 0.15f;

    // Analog Osc 1-2
    std::array<AnalogWave, 2> oscWave { AnalogWave::Saw, AnalogWave::Pulse };
    std::array<float, 2> oscSemi  { 0.0f, 0.0f };
    std::array<float, 2> oscFine  { 0.0f, 5.0f };
    std::array<float, 2> oscPW    { 0.5f, 0.5f };
    std::array<float, 2> oscLevel { 0.65f, 0.5f };

    // Digital Osc 3-4
    std::array<int, 2>   digTable { 13, 10 };
    std::array<float, 2> digSemi  { 0.0f, 12.0f };
    std::array<float, 2> digFine  { -4.0f, 4.0f };
    std::array<float, 2> digFM    { 0.0f, 0.0f };
    std::array<float, 2> digRing  { 0.0f, 0.0f };
    std::array<float, 2> digLevel { 0.35f, 0.0f };

    // Stereo Curtis Filter + HPF
    float fltCutoff   = 2800.0f;
    float fltSplit    = 0.0f;     // semitones (-12..+12)
    float fltRes      = 0.25f;
    bool  flt4Pole    = true;
    float fltEnvAmt   = 0.4f;     // -1..+1
    float fltKeytrack = 0.5f;     // 0..1
    float hpfCutoff   = 20.0f;

    // Tuned Feedback (Karplus-Strong / waveguide loop)
    float fbFreq    = 110.0f;     // Hz
    float fbAmt     = 0.0f;       // 0..0.95
    float fbDrive   = 0.2f;       // 0..1 (pre-filter drive)
    float fbDamping = 6500.0f;    // Hz

    // 3 Envelopes (0 = Filter, 1 = VCA, 2 = Aux)
    struct EnvParams { float a = 0.01f, d = 0.25f, s = 0.7f, r = 0.35f; };
    std::array<EnvParams, 3> env { { {0.01f, 0.3f, 0.35f, 0.35f},
                                     {0.008f, 0.2f, 0.8f, 0.35f},
                                     {0.02f, 0.4f, 0.0f, 0.3f} } };

    // 4 LFOs + 8-Slot Mod Matrix (from ModMatrix.h)
    std::array<LfoParams, 4> lfo{};
    std::array<ModSlot, 8>   modMatrix{};

    // 3-Tap Stereo Delay
    MultiTapPingPongDelay::Params delay{};

    // Output Dirt
    float dirtDecimate = 0.0f; // 0..1 sample-rate reduction
    float dirtHack     = 0.0f; // 0..1 bit reduction
    float dirtDrive    = 0.0f; // 0..1 post-delay saturation

    // 4x16 Sequencer
    double seqBpmDiv = 4.0; // steps per beat (4.0 = 16th notes)
    bool   seqEnabled = true;
    std::array<SeqLane, 4> seqLanes{};

    // Per-part constant-power pan & level (used in 4-Part Split/Layer Combo Mode)
    float partGainL = 1.0f;
    float partGainR = 1.0f;

    // Host / MIDI globals
    double bpm = 120.0;
    float  modWheel = 0.0f;
    float  aftertouch = 0.0f;
    float  pitchBendSemitones = 0.0f;
};

// Complete true-stereo per-voice SFAL EvoForge engine
struct EvolverVoice {
    static constexpr int kMaxBlockSize = 512;
    static constexpr int kControlBlockSize = 16; // control-rate mod eval every 16 samples
    static constexpr std::size_t kTunedFbSize = 4096; // covers down to ~23Hz at 96kHz

    int   voiceIndex = 0;
    int   midiNote   = -1;
    float velocity   = 0.0f;
    bool  isHeld     = false;
    bool  voiceActive = false;
    int   tailSilentSamples = 0;
    uint64_t age     = 0;

    float baseSampleRate = 48000.0f;
    float osSampleRate   = 96000.0f;

    float currentMidiNote = 60.0f;
    float targetMidiNote  = 60.0f;

    // 2x Oversampling (stereo, per-voice, pre-allocated in prepare)
    juce::dsp::Oversampling<float> oversampling {
        2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true, false
    };
    juce::AudioBuffer<float> osWorkBuffer;

    // Oscillators (2x Analog PolyBLEP + 2x 12-bit Digital Wavetable)
    std::array<PolyBLEPOscillator, 2>  analogOsc;
    std::array<DigitalWavetableOsc, 2> digitalOsc;
    const ProphetVSWavetables*         wavetables = nullptr;

    // Stereo Curtis filter & Digital HPF (run at 2x oversampled rate)
    StereoCurtisFilter filter;
    OnePoleHPF hpfL, hpfR;
    float lastHpfCutoff = -1.0f;
    float lastFbDampCutoff = -1.0f;

    // Tuned Feedback delay lines (run at 2x oversampled rate)
    FractionalDelay<kTunedFbSize> fbDelayL, fbDelayR;
    OnePoleLPF fbDampL, fbDampR;
    DCBlocker  fbDcL, fbDcR;
    float      fbLastL = 0.0f;
    float      fbLastR = 0.0f;

    // Smoothers (to eliminate zipper noise from knobs, presets, LFO / sequencer)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> fltCutoffSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> hpfCutoffSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         fltSplitSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         fltResSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         fbAmtSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         fbFreqSmooth;

    // 4 ms click-free voice-steal fade-out ramp
    bool  stealing = false;
    float stealGain = 1.0f;
    float stealStep = 0.0f;
    int   pendingNote = -1;
    float pendingVel  = 0.0f;
    uint64_t pendingAge = 0;

    // Envelopes (base rate) & 4-LFO + 8-Slot Mod Engine
    std::array<SimpleADSR, 3> env;
    VoiceModEngine modEngine;

    // 4x16 Per-voice Step Sequencer
    StepSequencer4x16 seq;

    // Per-voice 3-Tap Stereo Ping-Pong Delay (base rate)
    MultiTapPingPongDelay delay;

    // Output Dirt stage (Decimate -> Hack -> Drive, base rate)
    OutputDirt outputDirt;

    // Per-voice analog slop offsets (unique deterministic seed per voice)
    FastRandom slopRng;
    std::array<float, 4> slopOffset{};

    void prepare(double sampleRate, int maxBlockSize, int index, const ProphetVSWavetables* wtBank = nullptr) {
        voiceIndex = index;
        wavetables = wtBank;
        baseSampleRate = static_cast<float>(std::max(sampleRate, 8000.0));
        osSampleRate = baseSampleRate * 2.0f;

        oversampling.reset();
        oversampling.initProcessing(static_cast<std::size_t>(std::max(maxBlockSize, kMaxBlockSize)));
        osWorkBuffer.setSize(2, std::max(maxBlockSize, kMaxBlockSize), false, true, true);

        for (auto& o : analogOsc)  o.setSampleRate(osSampleRate);
        for (auto& o : digitalOsc) o.setSampleRate(osSampleRate);

        filter.setSampleRate(osSampleRate);
        hpfL.setCutoff(20.0f, osSampleRate);
        hpfR.setCutoff(20.0f, osSampleRate);

        fbDampL.setCutoff(6500.0f, osSampleRate);
        fbDampR.setCutoff(6500.0f, osSampleRate);
        fbDcL.setSampleRate(osSampleRate);
        fbDcR.setSampleRate(osSampleRate);

        fltCutoffSmooth.reset(osSampleRate, 0.015);
        hpfCutoffSmooth.reset(osSampleRate, 0.015);
        fltSplitSmooth.reset(osSampleRate, 0.018);
        fltResSmooth.reset(osSampleRate, 0.018);
        fbAmtSmooth.reset(osSampleRate, 0.018);
        fbFreqSmooth.reset(osSampleRate, 0.018);
        stealStep = 1.0f / std::max(1.0f, baseSampleRate * 0.004f); // 4 ms fade-out

        for (auto& e : env) e.setSampleRate(baseSampleRate);
        delay.setSampleRate(baseSampleRate);
        slopRng.seed(0x9E3779B9u ^ static_cast<uint32_t>(index + 1) * 2654435761u);
        for (auto& s : slopOffset) s = slopRng.nextFloatBipolar();

        reset();
    }

    void reset() noexcept {
        midiNote = -1;
        isHeld = false;
        voiceActive = false;
        tailSilentSamples = 0;
        velocity = 0.0f;
        age = 0;
        for (auto& o : analogOsc)  o.reset();
        for (auto& o : digitalOsc) o.reset();
        filter.reset();
        hpfL.reset();
        hpfR.reset();
        lastHpfCutoff = -1.0f;
        lastFbDampCutoff = -1.0f;
        fbDelayL.reset();
        fbDelayR.reset();
        fbDampL.reset();
        fbDampR.reset();
        fbDcL.reset();
        fbDcR.reset();
        fbLastL = fbLastR = 0.0f;
        for (auto& e : env) e.reset();
        modEngine.reset();
        seq.reset();
        delay.reset();
        outputDirt.reset();
        oversampling.reset();
        stealing = false;
        stealGain = 1.0f;
        pendingNote = -1;
    }

    bool isActive() const noexcept {
        return voiceActive;
    }

    void noteOn(int note, float vel, uint64_t currentAge, const EvolverVoiceParams& p, bool isSteal = false) noexcept {
        // Click-free 4 ms micro-fade when stealing an already active voice
        if (isSteal && voiceActive && !stealing) {
            stealing = true;
            stealGain = 1.0f;
            pendingNote = note;
            pendingVel  = std::clamp(vel, 0.0f, 1.0f);
            pendingAge  = currentAge;
            return;
        }
        startNoteImmediate(note, vel, currentAge, p);
    }

    void startNoteImmediate(int note, float vel, uint64_t currentAge, const EvolverVoiceParams& p) noexcept {
        const bool wasActive = isActive();
        stealing = false;
        stealGain = 1.0f;
        pendingNote = -1;
        midiNote = note;
        velocity = std::clamp(vel, 0.0f, 1.0f);
        isHeld = true;
        voiceActive = true;
        tailSilentSamples = 0;
        age = currentAge;

        targetMidiNote = static_cast<float>(note);
        if (!wasActive || p.glideTime <= 0.001f)
            currentMidiNote = targetMidiNote;

        // Refresh slight analog drift per note
        for (auto& s : slopOffset)
            s = slopRng.nextFloatBipolar();

        for (int i = 0; i < 3; ++i) {
            env[static_cast<std::size_t>(i)].setParams(
                p.env[static_cast<std::size_t>(i)].a,
                p.env[static_cast<std::size_t>(i)].d,
                p.env[static_cast<std::size_t>(i)].s,
                p.env[static_cast<std::size_t>(i)].r
            );
            env[static_cast<std::size_t>(i)].noteOn();
        }

        modEngine.noteOn(p.lfo, 0xA511E9B3u ^ static_cast<uint32_t>(currentAge * 193u + static_cast<uint64_t>(voiceIndex * 31)));

        if (!wasActive) {
            fltCutoffSmooth.setCurrentAndTargetValue(std::clamp(p.fltCutoff, 25.0f, osSampleRate * 0.43f));
            hpfCutoffSmooth.setCurrentAndTargetValue(std::clamp(p.hpfCutoff, 15.0f, osSampleRate * 0.43f));
            fltSplitSmooth.setCurrentAndTargetValue(p.fltSplit);
            fltResSmooth.setCurrentAndTargetValue(std::clamp(p.fltRes, 0.0f, 1.0f));
            fbAmtSmooth.setCurrentAndTargetValue(std::clamp(p.fbAmt, 0.0f, 0.96f));
            fbFreqSmooth.setCurrentAndTargetValue(std::clamp(p.fbFreq, 25.0f, 4000.0f));
            seq.reset();
        }
    }

    void noteOff() noexcept {
        isHeld = false;
        for (auto& e : env) e.noteOff();
    }

    // Zero-allocation block render (accumulates stereo output into outL, outR)
    void render(float* outL, float* outR, int numSamples, const EvolverVoiceParams& p) noexcept {
        if (!isActive() || numSamples <= 0) return;

        // Update envelope parameters once per block
        for (int i = 0; i < 3; ++i) {
            env[static_cast<std::size_t>(i)].setParams(
                p.env[static_cast<std::size_t>(i)].a,
                p.env[static_cast<std::size_t>(i)].d,
                p.env[static_cast<std::size_t>(i)].s,
                p.env[static_cast<std::size_t>(i)].r
            );
        }

        // Sync lane configs into voice sequencer without resetting phase/current
        for (int i = 0; i < 4; ++i) {
            auto& dst = seq.lanes[static_cast<std::size_t>(i)];
            const auto& src = p.seqLanes[static_cast<std::size_t>(i)];
            dst.steps  = src.steps;
            dst.rests  = src.rests;
            dst.length = src.length;
            dst.dest   = src.dest;
            dst.depth  = src.depth;
            dst.slew   = src.slew;
        }

        int offset = 0;
        while (offset < numSamples) {
            // Evaluate control-rate modulation every kControlBlockSize (16) samples
            const int chunk = std::min(numSamples - offset, kControlBlockSize);
            renderChunk(outL + offset, outR + offset, chunk, p);
            offset += chunk;
        }
    }

private:
    void renderChunk(float* outL, float* outR, int chunkSize, const EvolverVoiceParams& p) noexcept {
        const float keytrack = (currentMidiNote - 60.0f) / 60.0f; // -1..+1 around C4
        const float controlSr = baseSampleRate / static_cast<float>(std::max(1, chunkSize));

        // Evaluate 4-LFO + 8-Slot Mod Matrix once per chunk (O(1) lookup below)
        modEngine.evaluate(controlSr, p.bpm, p.lfo, p.modMatrix,
                           env[0].level, env[1].level, velocity,
                           p.modWheel, p.aftertouch, keytrack);

        // Advance 4x16 step sequencer at block rate (when enabled for this part)
        if (p.seqEnabled) {
            for (int s = 0; s < chunkSize; ++s)
                seq.advance(static_cast<double>(baseSampleRate), p.bpm, p.seqBpmDiv);
        }

        // Combine sequencer + Mod Matrix offsets with safe clamping
        const float modPitchAll = std::clamp(seq.getModValue(SeqDest::PitchAll) * 12.0f + modEngine.get(ModDest::PitchAll) * 12.0f, -24.0f, 24.0f);
        const float modOsc12    = std::clamp(seq.getModValue(SeqDest::Osc12Pitch) * 12.0f + modEngine.get(ModDest::Osc12Pitch) * 12.0f, -24.0f, 24.0f);
        const float modOsc34    = std::clamp(seq.getModValue(SeqDest::Osc34Pitch) * 12.0f + modEngine.get(ModDest::Osc34Pitch) * 12.0f, -24.0f, 24.0f);
        const float modPW12     = modEngine.get(ModDest::Osc12PW) * 0.4f;
        const float modFM3      = modEngine.get(ModDest::Osc3FM) * 0.5f;
        const float modRing3    = modEngine.get(ModDest::Osc3Ring);
        const float modWtPos    = seq.getModValue(SeqDest::WavetablePos);
        const float modCutoff   = seq.getModValue(SeqDest::FilterCutoff) + modEngine.get(ModDest::FilterCutoff);
        const float modSplit    = (seq.getModValue(SeqDest::FilterSplit) + modEngine.get(ModDest::FilterSplit)) * 12.0f;
        const float modRes      = seq.getModValue(SeqDest::FilterRes) + modEngine.get(ModDest::FilterRes) * 0.5f;
        const float modFbFreq   = seq.getModValue(SeqDest::TunedFbFreq) + modEngine.get(ModDest::TunedFbFreq);
        const float modFbAmt    = seq.getModValue(SeqDest::TunedFbAmt) + modEngine.get(ModDest::TunedFbAmt) * 0.5f;
        const float modDlyFb    = seq.getModValue(SeqDest::DelayFeedback) + modEngine.get(ModDest::DelayFb) * 0.5f;
        const float modDriveHack = seq.getModValue(SeqDest::DriveHack);
        const float modAmp      = modEngine.get(ModDest::VcaLevel) * 0.5f;

        // Update glide smoothly
        if (p.glideTime > 0.001f) {
            const float glideCoeff = 1.0f - std::exp(-static_cast<float>(chunkSize) / (p.glideTime * baseSampleRate));
            currentMidiNote += glideCoeff * (targetMidiNote - currentMidiNote);
        } else {
            currentMidiNote = targetMidiNote;
        }

        // Prepare oversampling block
        juce::dsp::AudioBlock<float> baseBlock(osWorkBuffer.getArrayOfWritePointers(), 2, static_cast<std::size_t>(chunkSize));
        baseBlock.clear();
        auto osBlock = oversampling.processSamplesUp(baseBlock);
        const int osSamples = static_cast<int>(osBlock.getNumSamples());
        float* osL = osBlock.getChannelPointer(0);
        float* osR = osBlock.getChannelPointer(1);

        // Precompute oscillator frequencies
        const float slopSemis = p.analogSlop * 0.35f;
        const float baseNote  = currentMidiNote + p.pitchBendSemitones + modPitchAll;

        const float f1 = midiNoteToHz(baseNote + p.oscSemi[0] + p.oscFine[0] * 0.01f + modOsc12 + slopOffset[0] * slopSemis);
        const float f2 = midiNoteToHz(baseNote + p.oscSemi[1] + p.oscFine[1] * 0.01f + modOsc12 + slopOffset[1] * slopSemis);
        const float f3 = midiNoteToHz(baseNote + p.digSemi[0] + p.digFine[0] * 0.01f + modOsc34 + slopOffset[2] * slopSemis * 0.25f);
        const float f4 = midiNoteToHz(baseNote + p.digSemi[1] + p.digFine[1] * 0.01f + modOsc34 + slopOffset[3] * slopSemis * 0.25f);

        const float pw1 = std::clamp(p.oscPW[0] + modPW12, 0.05f, 0.95f);
        const float pw2 = std::clamp(p.oscPW[1] + modPW12, 0.05f, 0.95f);
        const float fm3 = std::clamp(p.digFM[0] + modFM3, 0.0f, 1.5f);
        const float fm4 = std::clamp(p.digFM[1], 0.0f, 1.5f);
        const float ring3 = std::clamp(p.digRing[0] + modRing3, 0.0f, 1.0f);
        const float wtMorph = std::clamp(modWtPos, 0.0f, 1.0f);

        const float targetRes = std::clamp(p.fltRes + modRes, 0.0f, 1.0f);
        const float targetFbAmt = std::clamp(p.fbAmt + modFbAmt, 0.0f, 0.96f);
        const float targetFbFreq = std::clamp(p.fbFreq * std::pow(2.0f, modFbFreq * 2.0f), 25.0f, 4000.0f);
        const float targetSplit = std::clamp(p.fltSplit + modSplit, -24.0f, 24.0f);
        const float preDriveGain = 1.0f + std::clamp(p.fbDrive + modDriveHack * 0.5f, 0.0f, 1.0f) * 3.5f;

        // Filter cutoff base (with env1 + keytrack + mod)
        const float env1CutoffOct = env[0].level * p.fltEnvAmt * 5.0f;
        const float keytrackOct   = keytrack * p.fltKeytrack * 4.0f;
        const float targetCutoff  = std::clamp(
            p.fltCutoff * std::pow(2.0f, env1CutoffOct + keytrackOct + modCutoff * 4.0f),
            25.0f, osSampleRate * 0.43f
        );

        fltCutoffSmooth.setTargetValue(targetCutoff);
        hpfCutoffSmooth.setTargetValue(std::clamp(p.hpfCutoff, 15.0f, osSampleRate * 0.43f));
        fltSplitSmooth.setTargetValue(targetSplit);
        fltResSmooth.setTargetValue(targetRes);
        fbAmtSmooth.setTargetValue(targetFbAmt);
        fbFreqSmooth.setTargetValue(targetFbFreq);

        if (std::fabs(p.fbDamping - lastFbDampCutoff) > 0.05f) {
            lastFbDampCutoff = p.fbDamping;
            fbDampL.setCutoff(p.fbDamping, osSampleRate);
            fbDampR.setCutoff(p.fbDamping, osSampleRate);
        }

        // === 2x Oversampled Core Loop ===
        for (int s = 0; s < osSamples; ++s) {
            const float curCutoff = fltCutoffSmooth.getNextValue();
            const float curHpf    = hpfCutoffSmooth.getNextValue();
            const float curSplit  = fltSplitSmooth.getNextValue();
            const float curRes    = fltResSmooth.getNextValue();
            const float curFbAmt  = fbAmtSmooth.getNextValue();
            const float curFbFreq = fbFreqSmooth.getNextValue();

            const float o1 = analogOsc[0].process(f1, p.oscWave[0], pw1) * p.oscLevel[0];
            const float o2 = analogOsc[1].process(f2, p.oscWave[1], pw2) * p.oscLevel[1];

            // Compute Osc 4 first so it can drive Osc 3 FM & Ring Mod (Prophet-VS / Evolver style)
            float o4 = 0.0f;
            float o3 = 0.0f;
            if (wavetables != nullptr) {
                o4 = digitalOsc[1].process(*wavetables, f4, p.digTable[1], o2 * fm4, wtMorph);
                o3 = digitalOsc[0].process(*wavetables, f3, p.digTable[0], o4 * fm3, wtMorph);
            }

            const float d3 = (o3 * (1.0f - ring3) + (o3 * o4) * ring3) * p.digLevel[0];
            const float d4 = (o4 * (1.0f - p.digRing[1]) + (o4 * o2) * p.digRing[1]) * p.digLevel[1];

            float sumL = (o1 * 0.65f + o2 * 0.35f + d3 * 0.65f + d4 * 0.35f) * 0.45f;
            float sumR = (o1 * 0.35f + o2 * 0.65f + d3 * 0.35f + d4 * 0.65f) * 0.45f;

            sumL += fbLastL * curFbAmt;
            sumR += fbLastR * curFbAmt;

            StereoSample pre {
                fastTanh(sumL * preDriveGain),
                fastTanh(sumR * preDriveGain)
            };

            StereoSample post = filter.process(pre, curCutoff, curSplit, curRes, p.flt4Pole);

            if (std::fabs(curHpf - lastHpfCutoff) > 0.05f) {
                lastHpfCutoff = curHpf;
                hpfL.setCutoff(curHpf, osSampleRate);
                hpfR.setCutoff(curHpf, osSampleRate);
            }
            post.L = hpfL.process(post.L);
            post.R = hpfR.process(post.R);

            const float fbDelaySamples = std::clamp(osSampleRate / curFbFreq, 4.0f, static_cast<float>(kTunedFbSize - 6));

            const float delayedL = fbDelayL.read(fbDelaySamples);
            const float delayedR = fbDelayR.read(fbDelaySamples);
            fbLastL = flushDenormal(fbDcL.process(fbDampL.process(fastTanh(delayedL))));
            fbLastR = flushDenormal(fbDcR.process(fbDampR.process(fastTanh(delayedR))));

            fbDelayL.write(flushDenormal(post.L));
            fbDelayR.write(flushDenormal(post.R));

            osL[s] = post.L;
            osR[s] = post.R;
        }

        // Downsample back to base sample rate BEFORE VCA & 3-tap delay
        oversampling.processSamplesDown(baseBlock);

        // Prepare delay params with sequencer + Mod Matrix modulation
        MultiTapPingPongDelay::Params dlyP = p.delay;
        dlyP.tapTimeSec[0] = std::clamp(dlyP.tapTimeSec[0] + (seq.getModValue(SeqDest::DelayTap1Time) + modEngine.get(ModDest::DelayTap1)) * 0.25f, 0.005f, 1.2f);
        dlyP.tapTimeSec[1] = std::clamp(dlyP.tapTimeSec[1] + (seq.getModValue(SeqDest::DelayTap2Time) + modEngine.get(ModDest::DelayTap2)) * 0.25f, 0.005f, 1.2f);
        dlyP.tapTimeSec[2] = std::clamp(dlyP.tapTimeSec[2] + (seq.getModValue(SeqDest::DelayTap3Time) + modEngine.get(ModDest::DelayTap3)) * 0.25f, 0.005f, 1.2f);
        dlyP.feedback      = std::clamp(dlyP.feedback + modDlyFb, 0.0f, 0.95f);

        OutputDirt::Params dirtP;
        dirtP.decimate = std::clamp(p.dirtDecimate + modDriveHack * 0.3f + modEngine.get(ModDest::DirtDecimate) * 0.5f, 0.0f, 1.0f);
        dirtP.hack     = std::clamp(p.dirtHack + modDriveHack * 0.3f + modEngine.get(ModDest::DirtHack) * 0.5f, 0.0f, 1.0f);
        dirtP.drive    = 1.0f + std::clamp(p.dirtDrive + modDriveHack * 0.4f + modEngine.get(ModDest::DirtDrive) * 0.5f, 0.0f, 1.0f) * 4.0f;

        const float* baseL = baseBlock.getChannelPointer(0);
        const float* baseR = baseBlock.getChannelPointer(1);

        // === Base Rate Post-Loop: VCA -> 3-Tap Stereo Ping-Pong Delay -> Output Dirt ===
        for (int s = 0; s < chunkSize; ++s) {
            env[0].process();
            const float ampEnv = env[1].process();
            env[2].process();

            const float vcaGain = ampEnv * std::clamp(velocity + modAmp, 0.0f, 1.5f);
            StereoSample sig { baseL[s] * vcaGain, baseR[s] * vcaGain };

            sig = delay.process(sig, dlyP);
            sig = outputDirt.process(sig, dirtP);

            // Apply 4 ms click-free voice-steal micro-fade if pending
            float sGain = 1.0f;
            if (stealing) {
                sGain = stealGain;
                stealGain -= stealStep;
                if (stealGain <= 0.0f) {
                    const int pn = pendingNote;
                    const float pv = pendingVel;
                    const uint64_t pa = pendingAge;
                    outL[s] += sig.L * p.masterGain * p.partGainL * sGain;
                    outR[s] += sig.R * p.masterGain * p.partGainR * sGain;
                    reset();
                    startNoteImmediate(pn, pv, pa, p);
                    continue;
                }
            }

            outL[s] += sig.L * p.masterGain * p.partGainL * sGain;
            outR[s] += sig.R * p.masterGain * p.partGainR * sGain;

            // Voice auto-sleep once VCA finishes AND delay tail drops below -72 dB for 100 ms
            if (!stealing && !env[1].isActive()) {
                if (std::fabs(sig.L) + std::fabs(sig.R) < 0.00025f) {
                    if (++tailSilentSamples > static_cast<int>(baseSampleRate * 0.1f)) {
                        voiceActive = false;
                        break;
                    }
                } else {
                    tailSilentSamples = 0;
                }
            }
        }
    }
};

} // namespace dsp
