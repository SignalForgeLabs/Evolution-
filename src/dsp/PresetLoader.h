#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include "FactoryPresets50.h"

namespace sfal::presets {

inline void applyPresetOnMessageThread(juce::AudioProcessorValueTreeState& apvts,
                                       const ::dsp::FactoryPreset& p)
{
    JUCE_ASSERT_MESSAGE_THREAD;

    auto setParam = [&apvts](const juce::String& id, float rawValue) {
        if (auto* param = apvts.getParameter(id)) {
            const float norm = param->convertTo0to1(rawValue);
            param->setValueNotifyingHost(norm);
        }
    };

    auto setBool = [&setParam](const juce::String& id, bool state) {
        setParam(id, state ? 1.0f : 0.0f);
    };

    auto setInt = [&setParam](const juce::String& id, int choiceOrInt) {
        setParam(id, static_cast<float>(choiceOrInt));
    };

    // --- Global ---
    setInt  ("voice_mode",  p.voice_mode);
    setParam("analog_slop", p.analog_slop);

    // --- Osc 1 & 2 (Analog) ---
    setInt  ("osc1_wave",  p.osc1_wave);
    setParam("osc1_semi",  p.osc1_semi);
    setParam("osc1_fine",  p.osc1_fine);
    setParam("osc1_pw",    p.osc1_pw);
    setParam("osc1_level", p.osc1_level);

    setInt  ("osc2_wave",  p.osc2_wave);
    setParam("osc2_semi",  p.osc2_semi);
    setParam("osc2_fine",  p.osc2_fine);
    setParam("osc2_pw",    p.osc2_pw);
    setParam("osc2_level", p.osc2_level);

    // --- Osc 3 & 4 (12-Bit Digital Wavetables) ---
    setInt  ("osc3_table", p.osc3_table);
    setParam("osc3_semi",  p.osc3_semi);
    setParam("osc3_fine",  p.osc3_fine);
    setParam("osc3_fm",    p.osc3_fm);
    setParam("osc3_ring",  p.osc3_ring);
    setParam("osc3_level", p.osc3_level);

    setInt  ("osc4_table", p.osc4_table);
    setParam("osc4_semi",  p.osc4_semi);
    setParam("osc4_fine",  p.osc4_fine);
    setParam("osc4_fm",    p.osc4_fm);
    setParam("osc4_ring",  p.osc4_ring);
    setParam("osc4_level", p.osc4_level);

    // --- Stereo Curtis Filter & HPF ---
    setParam("flt_cutoff",   p.flt_cutoff);
    setParam("flt_split",    p.flt_split);
    setParam("flt_res",      p.flt_res);
    setBool ("flt_4pole",    p.flt_4pole);
    setParam("flt_env_amt",  p.flt_env_amt);
    setParam("flt_keytrack", p.flt_keytrack);
    setParam("hpf_cutoff",   p.hpf_cutoff);

    // --- Tuned Feedback Loop (drive 1..6 -> 0..1, damping 0..0.9 -> cutoff Hz) ---
    setParam("fb_freq",    p.fb_freq);
    setParam("fb_amt",     p.fb_amt);
    setParam("fb_drive",   std::clamp((p.fb_drive - 1.0f) / 5.0f, 0.0f, 1.0f));
    setParam("fb_damping", std::clamp(16000.0f - p.fb_damping * 15000.0f, 400.0f, 16000.0f));

    // --- Per-Voice 3-Tap Ping-Pong Delay (ms -> sec, damping 0..0.9 -> cutoff Hz) ---
    setParam("dly_t1_time",  p.dly_t1_ms * 0.001f);
    setParam("dly_t1_lvl",   p.dly_t1_lvl);
    setParam("dly_t2_time",  p.dly_t2_ms * 0.001f);
    setParam("dly_t2_lvl",   p.dly_t2_lvl);
    setParam("dly_t3_time",  p.dly_t3_ms * 0.001f);
    setParam("dly_t3_lvl",   p.dly_t3_lvl);
    setParam("dly_fb",       p.dly_fb);
    setParam("dly_damp",     std::clamp(16000.0f - p.dly_damp * 15000.0f, 400.0f, 16000.0f));
    setBool ("dly_pingpong", p.dly_pingpong);
    setBool ("dly_hard_pp",  p.dly_hard_pp);

    // --- Output Dirt (drive 1..5 -> 0..1) ---
    setParam("dirt_decimate", p.dirt_decimate);
    setParam("dirt_hack",     p.dirt_hack);
    setParam("dirt_drive",    std::clamp((p.dirt_drive - 1.0f) / 4.0f, 0.0f, 1.0f));

    // --- Envelopes (env1 = Filter, env2 = VCA) ---
    setParam("env1_a", p.flt_a); setParam("env1_d", p.flt_d);
    setParam("env1_s", p.flt_s); setParam("env1_r", p.flt_r);

    setParam("env2_a", p.vca_a); setParam("env2_d", p.vca_d);
    setParam("env2_s", p.vca_s); setParam("env2_r", p.vca_r);

    // --- 4x16 Step Sequencer ---
    setParam("seq_bpm_div", static_cast<float>(p.seq_bpm_div));

    for (size_t laneIdx = 0; laneIdx < p.seq_lanes.size(); ++laneIdx) {
        const auto& lane = p.seq_lanes[laneIdx];
        const juce::String prefix = "seq_lane" + juce::String(laneIdx + 1) + "_";

        setInt  (prefix + "dest",  static_cast<int>(lane.dest));
        setInt  (prefix + "len",   lane.length);
        setParam(prefix + "depth", lane.depth);
        setParam(prefix + "slew",  lane.slew);

        const bool isPitchLane = (lane.dest == ::dsp::SeqDest::PitchAll ||
                                  lane.dest == ::dsp::SeqDest::Osc12Pitch ||
                                  lane.dest == ::dsp::SeqDest::Osc34Pitch);
        for (size_t stepIdx = 0; stepIdx < lane.steps.size(); ++stepIdx) {
            float v = lane.steps[stepIdx];
            v = isPitchLane ? std::clamp(v / 12.0f, 0.0f, 1.0f) : std::clamp(v, 0.0f, 1.0f);
            setParam(prefix + "step" + juce::String(stepIdx), v);
            setBool (prefix + "rest" + juce::String(stepIdx), false);
        }
    }
}

// Lifetime-safe entry point: dispatches to the Message Thread if called from MIDI/Program Change or a worker thread
inline void loadFactoryPreset(juce::AudioProcessorValueTreeState& apvts,
                              int presetIndex,
                              const std::weak_ptr<std::atomic<bool>>& aliveFlag = {})
{
    if (presetIndex < 0 || presetIndex >= static_cast<int>(kFactoryPresets50.size()))
        return;

    const auto& preset = kFactoryPresets50[static_cast<size_t>(presetIndex)];

    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating();
        mm != nullptr && mm->isThisTheMessageThread()) {
        applyPresetOnMessageThread(apvts, preset);
    } else {
        juce::MessageManager::callAsync([&apvts, &preset, aliveFlag]() {
            if (!aliveFlag.expired()) {
                if (auto guard = aliveFlag.lock(); guard && !guard->load(std::memory_order_acquire))
                    return;
            } else if (aliveFlag.owner_before(std::weak_ptr<std::atomic<bool>>{}) ||
                       std::weak_ptr<std::atomic<bool>>{}.owner_before(aliveFlag)) {
                return;
            }
            applyPresetOnMessageThread(apvts, preset);
        });
    }
}

} // namespace sfal::presets
