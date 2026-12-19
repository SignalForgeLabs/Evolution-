#pragma once
#include <array>
#include <string_view>
#include "StepSequencer4x16.h"

namespace dsp {

struct PresetSeqLane {
    SeqDest dest   = SeqDest::Off;
    int     length = 16;
    float   depth  = 0.0f;
    float   slew   = 0.01f;
    std::array<float, 16> steps{};
};

struct FactoryPreset {
    std::string_view name;
    std::string_view category;

    // Global
    int   voice_mode   = 1;     // 0 = Poly 8, 1 = Poly 16, 2 = 4-Voice Combo
    float analog_slop  = 0.15f; // 0..1

    // Osc 1-2 (Analog: 0=Saw, 1=Tri, 2=SawTri, 3=Pulse)
    int   osc1_wave = 0; float osc1_semi = 0.0f;  float osc1_fine = -4.0f; float osc1_pw = 0.5f;  float osc1_level = 0.6f;
    int   osc2_wave = 3; float osc2_semi = 0.0f;  float osc2_fine =  4.0f; float osc2_pw = 0.35f; float osc2_level = 0.4f;

    // Osc 3-4 (12-bit Prophet-VS Wavetables: 0..31)
    int   osc3_table = 13; float osc3_semi = 0.0f;  float osc3_fine = -6.0f; float osc3_fm = 0.0f; float osc3_ring = 0.0f; float osc3_level = 0.7f;
    int   osc4_table = 10; float osc4_semi = 12.0f; float osc4_fine =  6.0f; float osc4_fm = 0.0f; float osc4_ring = 0.0f; float osc4_level = 0.5f;

    // Stereo Curtis Filter & HPF
    float flt_cutoff   = 1800.0f; // Hz
    float flt_split    = 0.0f;    // Semitones (-12..+12)
    float flt_res      = 0.25f;   // 0..1
    bool  flt_4pole    = true;
    float flt_env_amt  = 0.45f;   // -1..+1
    float flt_keytrack = 0.5f;
    float hpf_cutoff   = 45.0f;   // Hz

    // Tuned Feedback Loop
    float fb_freq    = 220.0f; // Hz (or pitch-tracked offset)
    float fb_amt     = 0.0f;   // 0..0.95
    float fb_drive   = 1.2f;   // 1.0..6.0
    float fb_damping = 0.3f;   // 0..0.9

    // Per-Voice 3-Tap Ping-Pong Delay (times in ms)
    float dly_t1_ms = 125.0f; float dly_t1_lvl = 0.45f;
    float dly_t2_ms = 250.0f; float dly_t2_lvl = 0.35f;
    float dly_t3_ms = 375.0f; float dly_t3_lvl = 0.25f;
    float dly_fb    = 0.40f;
    float dly_damp  = 0.35f;
    bool  dly_pingpong = true;
    bool  dly_hard_pp  = false;

    // Output Dirt
    float dirt_decimate = 0.0f; // 0..1
    float dirt_hack     = 0.0f; // 0..1 (bit reduction)
    float dirt_drive    = 1.0f; // 1.0..5.0

    // Envelopes (A, D, S, R in seconds / 0..1)
    float vca_a = 0.01f, vca_d = 0.4f, vca_s = 0.7f, vca_r = 0.6f;
    float flt_a = 0.02f, flt_d = 0.6f, flt_s = 0.3f, flt_r = 0.5f;

    // 4x16 Step Sequencer
    double seq_bpm_div = 4.0; // 4.0 = 16th notes, 2.0 = 8th notes
    std::array<PresetSeqLane, 4> seq_lanes{};
};

inline constexpr std::array<FactoryPreset, 5> kFactoryPresets = {{

    // =========================================================================
    // 1. GLASS HORIZON — Wide Stereo Pad & Ping-Pong
    // =========================================================================
    {
        .name = "Glass Horizon", .category = "Pad",
        .voice_mode = 1, .analog_slop = 0.22f,
        .osc1_wave = 0, .osc1_semi = 0.0f,   .osc1_fine = -7.0f, .osc1_level = 0.35f,
        .osc2_wave = 1, .osc2_semi = -12.0f, .osc2_fine =  5.0f, .osc2_level = 0.30f,
        .osc3_table = 13, /* Crystal Pad */ .osc3_semi = 0.0f,  .osc3_fine = -5.0f, .osc3_fm = 0.12f, .osc3_level = 0.75f,
        .osc4_table = 10, /* Glass Harp  */ .osc4_semi = 12.0f, .osc4_fine =  7.0f, .osc4_level = 0.55f,
        .flt_cutoff = 1400.0f, .flt_split = 5.5f, .flt_res = 0.32f, .flt_4pole = true,
        .flt_env_amt = 0.55f, .flt_keytrack = 0.65f, .hpf_cutoff = 60.0f,
        .fb_amt = 0.12f, .fb_drive = 1.15f, .fb_damping = 0.45f,
        .dly_t1_ms = 180.0f, .dly_t1_lvl = 0.50f,
        .dly_t2_ms = 360.0f, .dly_t2_lvl = 0.40f,
        .dly_t3_ms = 540.0f, .dly_t3_lvl = 0.30f,
        .dly_fb = 0.58f, .dly_damp = 0.30f, .dly_pingpong = true, .dly_hard_pp = false,
        .vca_a = 0.45f, .vca_d = 1.2f, .vca_s = 0.85f, .vca_r = 1.8f,
        .flt_a = 0.80f, .flt_d = 1.6f, .flt_s = 0.45f, .flt_r = 1.5f,
        .seq_bpm_div = 2.0,
        .seq_lanes = {{
            { SeqDest::FilterSplit, 8, 0.45f, 0.08f, { 0.2f, 0.6f, 0.9f, 0.5f, -0.3f, -0.7f, -0.4f, 0.1f } },
            { SeqDest::Off }, { SeqDest::Off }, { SeqDest::Off }
        }}
    },

    // =========================================================================
    // 2. BOWED WIRE — Tuned Feedback / Karplus-Strong Resonance
    // =========================================================================
    {
        .name = "Bowed Wire", .category = "Pluck / Bowed",
        .voice_mode = 0, .analog_slop = 0.10f,
        .osc1_wave = 0, .osc1_semi = 0.0f, .osc1_fine = 0.0f, .osc1_level = 0.45f,
        .osc2_wave = 2, .osc2_semi = 0.0f, .osc2_fine = 3.0f, .osc2_level = 0.25f,
        .osc3_table = 8,  /* VS Bell 1    */ .osc3_semi = 0.0f, .osc3_fm = 0.25f, .osc3_level = 0.65f,
        .osc4_table = 14, /* Metallic Gong*/ .osc4_semi = 7.0f, .osc4_level = 0.30f,
        .flt_cutoff = 2600.0f, .flt_split = 2.5f, .flt_res = 0.45f, .flt_4pole = true,
        .flt_env_amt = 0.40f, .flt_keytrack = 0.80f, .hpf_cutoff = 85.0f,
        .fb_freq = 220.0f, .fb_amt = 0.82f, .fb_drive = 2.1f, .fb_damping = 0.22f,
        .dly_t1_ms = 95.0f,  .dly_t1_lvl = 0.35f,
        .dly_t2_ms = 210.0f, .dly_t2_lvl = 0.28f,
        .dly_t3_ms = 340.0f, .dly_t3_lvl = 0.20f,
        .dly_fb = 0.42f, .dly_damp = 0.45f, .dly_pingpong = true, .dly_hard_pp = true,
        .vca_a = 0.008f, .vca_d = 0.65f, .vca_s = 0.40f, .vca_r = 0.85f,
        .flt_a = 0.005f, .flt_d = 0.45f, .flt_s = 0.25f, .flt_r = 0.60f,
        .seq_bpm_div = 4.0,
        .seq_lanes = {{
            { SeqDest::TunedFbAmt, 4, 0.20f, 0.04f, { 0.8f, 0.4f, 1.0f, 0.6f } },
            { SeqDest::Off }, { SeqDest::Off }, { SeqDest::Off }
        }}
    },

    // =========================================================================
    // 3. POLYMETRIC PULSE — 4x16 Step Sequencer Showcase (16 / 11 / 7 / 5)
    // =========================================================================
    {
        .name = "Polymetric Pulse", .category = "Sequence",
        .voice_mode = 0, .analog_slop = 0.12f,
        .osc1_wave = 3, .osc1_semi = -12.0f, .osc1_pw = 0.28f, .osc1_level = 0.65f,
        .osc2_wave = 0, .osc2_semi = 0.0f,   .osc2_fine = 6.0f, .osc2_level = 0.45f,
        .osc3_table = 24, /* Reedy Clav */ .osc3_semi = 0.0f,  .osc3_level = 0.70f,
        .osc4_table = 1,  /* Bright Saw */ .osc4_semi = 12.0f, .osc4_level = 0.35f,
        .flt_cutoff = 950.0f, .flt_split = 3.5f, .flt_res = 0.52f, .flt_4pole = true,
        .flt_env_amt = 0.60f, .flt_keytrack = 0.50f, .hpf_cutoff = 50.0f,
        .fb_amt = 0.25f, .fb_drive = 1.6f, .fb_damping = 0.35f,
        .dly_t1_ms = 125.0f, .dly_t1_lvl = 0.55f,
        .dly_t2_ms = 250.0f, .dly_t2_lvl = 0.40f,
        .dly_t3_ms = 375.0f, .dly_t3_lvl = 0.30f,
        .dly_fb = 0.48f, .dly_damp = 0.28f, .dly_pingpong = true, .dly_hard_pp = true,
        .dirt_decimate = 0.08f, .dirt_hack = 0.05f, .dirt_drive = 1.4f,
        .vca_a = 0.004f, .vca_d = 0.25f, .vca_s = 0.65f, .vca_r = 0.35f,
        .flt_a = 0.005f, .flt_d = 0.22f, .flt_s = 0.20f, .flt_r = 0.30f,
        .seq_bpm_div = 4.0,
        .seq_lanes = {{
            // Lane 1 (16 steps): Pitch pattern (semitone offsets)
            { SeqDest::PitchAll,     16, 1.0f,  0.002f, { 0, 0, 12, 0, 7, 0, 10, 7, 0, 3, 7, 12, 10, 7, 3, 0 } },
            // Lane 2 (11 steps): Filter Cutoff sweep
            { SeqDest::FilterCutoff, 11, 0.70f, 0.02f,  { 0.1f, 0.8f, 0.3f, 0.9f, 0.2f, 0.6f, 1.0f, 0.4f, 0.2f, 0.7f, 0.5f } },
            // Lane 3 (7 steps): Delay Tap 1 Time modulation
            { SeqDest::DelayTap1Time, 7, 0.35f, 0.05f,  { 0.0f, 0.3f, 0.6f, 0.2f, 0.8f, 0.4f, 0.1f } },
            // Lane 4 (5 steps): Output Drive/Hack accent
            { SeqDest::DriveHack,     5, 0.45f, 0.01f,  { 0.0f, 0.2f, 0.0f, 0.8f, 0.3f } }
        }}
    },

    // =========================================================================
    // 4. 12-BIT CHOIR GHOST — Vocal Formants + FM + Dark BBD Ping-Pong
    // =========================================================================
    {
        .name = "12-Bit Choir Ghost", .category = "Vocal / Pad",
        .voice_mode = 1, .analog_slop = 0.28f,
        .osc1_wave = 1, .osc1_semi = 0.0f, .osc1_fine = -5.0f, .osc1_level = 0.20f,
        .osc2_wave = 1, .osc2_semi = 0.0f, .osc2_fine =  5.0f, .osc2_level = 0.20f,
        .osc3_table = 20, /* Choir Pad */ .osc3_semi = 0.0f, .osc3_fine = -8.0f, .osc3_fm = 0.18f, .osc3_level = 0.85f,
        .osc4_table = 16, /* Vocal Ah  */ .osc4_semi = 0.0f, .osc4_fine =  8.0f, .osc4_level = 0.75f,
        .flt_cutoff = 1900.0f, .flt_split = 4.0f, .flt_res = 0.22f, .flt_4pole = false, // 2-pole for airy formants
        .flt_env_amt = 0.30f, .flt_keytrack = 0.60f, .hpf_cutoff = 110.0f,
        .fb_amt = 0.18f, .fb_drive = 1.25f, .fb_damping = 0.55f,
        .dly_t1_ms = 220.0f, .dly_t1_lvl = 0.50f,
        .dly_t2_ms = 440.0f, .dly_t2_lvl = 0.42f,
        .dly_t3_ms = 660.0f, .dly_t3_lvl = 0.35f,
        .dly_fb = 0.62f, .dly_damp = 0.65f, .dly_pingpong = true, .dly_hard_pp = false,
        .dirt_hack = 0.12f,
        .vca_a = 0.60f, .vca_d = 1.0f, .vca_s = 0.90f, .vca_r = 2.2f,
        .flt_a = 0.75f, .flt_d = 1.2f, .flt_s = 0.60f, .flt_r = 1.8f,
        .seq_bpm_div = 1.0,
        .seq_lanes = {{
            { SeqDest::FilterRes, 6, 0.25f, 0.12f, { 0.1f, 0.5f, 0.8f, 0.6f, 0.3f, 0.2f } },
            { SeqDest::Off }, { SeqDest::Off }, { SeqDest::Off }
        }}
    },

    // =========================================================================
    // 5. FORGE CRUNCH LEAD — Ring Mod + Decimate/Hack + Aggressive Resonance
    // =========================================================================
    {
        .name = "Forge Crunch Lead", .category = "Lead",
        .voice_mode = 0, .analog_slop = 0.18f,
        .osc1_wave = 0, .osc1_semi = 0.0f,   .osc1_fine = -6.0f, .osc1_level = 0.70f,
        .osc2_wave = 3, .osc2_semi = -12.0f, .osc2_pw = 0.40f,   .osc2_level = 0.55f,
        .osc3_table = 27, /* Sync Lead     */ .osc3_semi = 0.0f, .osc3_ring = 0.45f, .osc3_level = 0.65f,
        .osc4_table = 29, /* Harsh Aliased */ .osc4_semi = 7.0f, .osc4_level = 0.45f,
        .flt_cutoff = 1150.0f, .flt_split = 2.0f, .flt_res = 0.72f, .flt_4pole = true,
        .flt_env_amt = 0.75f, .flt_keytrack = 0.75f, .hpf_cutoff = 70.0f,
        .fb_amt = 0.35f, .fb_drive = 2.8f, .fb_damping = 0.20f,
        .dly_t1_ms = 85.0f,  .dly_t1_lvl = 0.45f,
        .dly_t2_ms = 170.0f, .dly_t2_lvl = 0.30f,
        .dly_t3_ms = 255.0f, .dly_t3_lvl = 0.20f,
        .dly_fb = 0.35f, .dly_damp = 0.40f, .dly_pingpong = true, .dly_hard_pp = true,
        .dirt_decimate = 0.22f, .dirt_hack = 0.28f, .dirt_drive = 2.4f,
        .vca_a = 0.005f, .vca_d = 0.30f, .vca_s = 0.85f, .vca_r = 0.25f,
        .flt_a = 0.008f, .flt_d = 0.35f, .flt_s = 0.40f, .flt_r = 0.25f,
        .seq_bpm_div = 4.0,
        .seq_lanes = {{
            { SeqDest::Off }, { SeqDest::Off }, { SeqDest::Off }, { SeqDest::Off }
        }}
    }
}};

} // namespace dsp
