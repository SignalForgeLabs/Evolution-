#pragma once

#include <array>
#include <string_view>
#include "FactoryPresets.h"

namespace sfal::presets {

using ::dsp::FactoryPreset;
using ::dsp::SeqDest;

// Compact musical preset builder (fills sensible defaults for unused fields)
constexpr FactoryPreset P(
    std::string_view name, std::string_view cat,
    // Osc 1-2: wave1, semi1, lvl1, wave2, semi2, lvl2
    int w1, float s1, float l1, int w2, float s2, float l2,
    // Osc 3-4: wt3, semi3, fm3, ring3, lvl3, wt4, semi4, lvl4
    int t3, float s3, float fm3, float rg3, float l3, int t4, float s4, float l4,
    // Filter: cutHz, splitSemi, res, 4pole, envAmt, hpfHz
    float cut, float spl, float res, bool p4, float fEnv, float hpf,
    // Tuned FB: amt, drive, damp
    float fbA, float fbD, float fbDp,
    // 3-Tap Ping-Pong: t1ms, t2ms, t3ms, fb, damp, pp, hardPP
    float d1, float d2, float d3, float dFb, float dDp, bool pp, bool hpp,
    // Dirt: dec, hack, drv
    float dec, float hck, float drv,
    // VCA ADSR: a, d, s, r
    float va, float vd, float vs, float vr,
    // Optional Lane 1 Sequencer: dest, len, depth, slew, steps
    SeqDest sqD = SeqDest::Off, int sqL = 16, float sqDp = 0.0f, float sqSl = 0.01f,
    std::array<float, 16> sqS = {}
) {
    FactoryPreset f{};
    f.name = name; f.category = cat;
    f.voice_mode = 1; f.analog_slop = 0.16f;
    f.osc1_wave = w1; f.osc1_semi = s1; f.osc1_fine = -5.0f; f.osc1_pw = 0.42f; f.osc1_level = l1;
    f.osc2_wave = w2; f.osc2_semi = s2; f.osc2_fine =  5.0f; f.osc2_pw = 0.35f; f.osc2_level = l2;
    f.osc3_table = t3; f.osc3_semi = s3; f.osc3_fine = -6.0f; f.osc3_fm = fm3; f.osc3_ring = rg3; f.osc3_level = l3;
    f.osc4_table = t4; f.osc4_semi = s4; f.osc4_fine =  6.0f; f.osc4_level = l4;
    f.flt_cutoff = cut; f.flt_split = spl; f.flt_res = res; f.flt_4pole = p4;
    f.flt_env_amt = fEnv; f.flt_keytrack = 0.6f; f.hpf_cutoff = hpf;
    f.fb_freq = 220.0f; f.fb_amt = fbA; f.fb_drive = fbD; f.fb_damping = fbDp;
    f.dly_t1_ms = d1; f.dly_t1_lvl = (dFb > 0.01f ? 0.45f : 0.0f);
    f.dly_t2_ms = d2; f.dly_t2_lvl = (dFb > 0.01f ? 0.32f : 0.0f);
    f.dly_t3_ms = d3; f.dly_t3_lvl = (dFb > 0.01f ? 0.22f : 0.0f);
    f.dly_fb = dFb; f.dly_damp = dDp; f.dly_pingpong = pp; f.dly_hard_pp = hpp;
    f.dirt_decimate = dec; f.dirt_hack = hck; f.dirt_drive = drv;
    f.vca_a = va; f.vca_d = vd; f.vca_s = vs; f.vca_r = vr;
    f.flt_a = va * 1.2f; f.flt_d = vd * 1.1f; f.flt_s = vs * 0.55f; f.flt_r = vr * 0.85f;
    f.seq_bpm_div = 4.0;
    f.seq_lanes[0] = { sqD, sqL, sqDp, sqSl, sqS };
    return f;
}

inline constexpr FactoryPreset WithSeq(
    FactoryPreset f,
    double bpmDiv,
    ::dsp::PresetSeqLane l1,
    ::dsp::PresetSeqLane l2 = { SeqDest::Off },
    ::dsp::PresetSeqLane l3 = { SeqDest::Off },
    ::dsp::PresetSeqLane l4 = { SeqDest::Off }
) {
    f.seq_bpm_div = bpmDiv;
    f.seq_lanes = {{ l1, l2, l3, l4 }};
    return f;
}

// 62 factory patches (50 core + 12 multi-lane polymetric sequences 51-62)
inline constexpr std::array<FactoryPreset, 62> kFactoryPresets50 = {{

    // =========================================================================
    // 1–10: PADS & ATMOSPHERES (Wide Curtis Split, 12-Bit Shimmer, Lush Tails)
    // =========================================================================
    P("01 Glass Horizon",     "Pad", 0,0,0.35f, 1,-12,0.30f, 13,0,0.12f,0,0.75f, 10,12,0.55f, 1400, 5.5f,0.30f,true, 0.50f, 60, 0.12f,1.15f,0.45f, 180,360,540,0.58f,0.30f,true,false, 0.00f,0.00f,1.0f, 0.55f,1.2f,0.85f,1.8f),
    P("02 12-Bit Choir Ghost","Pad", 1,0,0.20f, 1,0,0.20f,   20,0,0.18f,0,0.85f, 16,0,0.75f,  1900, 4.0f,0.22f,false,0.30f,110, 0.18f,1.25f,0.55f, 220,440,660,0.62f,0.65f,true,false, 0.00f,0.10f,1.0f, 0.65f,1.0f,0.90f,2.2f),
    P("03 Warm PWM Strings",  "Pad", 3,0,0.75f, 3,0,0.70f,    0,12,0.00f,0,0.20f, 13,0,0.25f, 2200, 3.5f,0.18f,false,0.35f, 80, 0.05f,1.10f,0.50f, 140,290,430,0.38f,0.45f,true,false, 0.00f,0.00f,1.0f, 0.40f,0.9f,0.88f,1.4f),
    P("04 Arctic Crystal",    "Pad", 1,0,0.15f, 0,-12,0.20f, 11,12,0.22f,0,0.80f,13,0,0.65f,  2800, 7.0f,0.35f,false,0.45f,140, 0.22f,1.20f,0.35f, 240,480,720,0.66f,0.25f,true,false, 0.00f,0.05f,1.0f, 0.70f,1.4f,0.80f,2.6f),
    P("05 Velvet Cathedral",  "Pad", 0,-12,0.50f,3,0,0.45f,   6,0,0.00f,0,0.60f, 23,12,0.45f, 1100, 4.5f,0.28f,true, 0.40f, 55, 0.15f,1.30f,0.60f, 260,520,780,0.64f,0.55f,true,false, 0.00f,0.00f,1.1f, 0.80f,1.5f,0.85f,2.4f),
    P("06 Solar Drift",       "Pad", 2,0,0.55f, 0,7,0.35f,   18,0,0.15f,0,0.65f, 19,12,0.50f, 1300,-6.0f,0.38f,true, 0.55f, 70, 0.20f,1.25f,0.50f, 195,390,585,0.55f,0.40f,true,false, 0.00f,0.04f,1.0f, 0.50f,1.1f,0.82f,1.9f),
    P("07 Vintage Tape Swell","Pad", 0,0,0.60f, 2,0,0.55f,   17,0,0.05f,0,0.40f,  4,-12,0.35f,1050, 2.5f,0.25f,true, 0.35f, 90, 0.10f,1.40f,0.70f, 160,330,500,0.48f,0.72f,true,false, 0.04f,0.06f,1.3f, 0.60f,1.0f,0.85f,1.6f),
    P("08 Nebula Fifths",     "Pad", 0,0,0.45f, 0,7,0.45f,   10,12,0.10f,0,0.55f, 20,7,0.50f, 1650, 6.5f,0.32f,false,0.48f, 85, 0.16f,1.15f,0.40f, 210,420,630,0.60f,0.38f,true,false, 0.00f,0.00f,1.0f, 0.75f,1.3f,0.84f,2.3f),
    P("09 Midnight Formant",  "Pad", 3,-12,0.45f,1,0,0.30f,  21,0,0.20f,0,0.75f, 18,0,0.60f,   900, 5.0f,0.42f,true, 0.52f, 65, 0.25f,1.35f,0.55f, 200,400,600,0.58f,0.50f,true,false, 0.00f,0.08f,1.1f, 0.45f,1.2f,0.80f,1.7f),
    P("10 Horizon Drone",     "Pad", 0,-12,0.55f,2,0,0.40f,  14,0,0.12f,0.15f,0.55f,13,12,0.45f,850, 8.0f,0.48f,true, 0.30f, 45, 0.42f,1.50f,0.48f, 280,560,840,0.68f,0.45f,true,false, 0.00f,0.05f,1.2f, 1.10f,1.6f,0.90f,3.0f),

    // =========================================================================
    // 11–18: KEYS, EP & ORGANS (Playable Polyphonic Chords)
    // =========================================================================
    P("11 Prophet Tine EP",   "Keys", 1,0,0.35f, 0,0,0.15f,  12,0,0.18f,0,0.85f, 10,12,0.30f, 3200, 2.0f,0.15f,false,0.35f, 65, 0.00f,1.15f,0.50f, 130,260,390,0.28f,0.50f,true,false, 0.00f,0.03f,1.1f, 0.004f,0.85f,0.25f,0.55f),
    P("12 Drawbar 888 Organ", "Keys", 1,-12,0.30f,1,0,0.25f,  4,0,0.00f,0,0.90f,  5,0,0.55f,  4200, 1.5f,0.12f,false,0.10f, 50, 0.08f,1.45f,0.45f,  85,170,255,0.20f,0.55f,true,false, 0.00f,0.00f,1.4f, 0.005f,0.10f,0.95f,0.12f),
    P("13 Funky Reedy Clav",  "Keys", 3,0,0.50f, 0,0,0.30f,  24,0,0.08f,0,0.85f,  2,12,0.30f, 2400, 1.8f,0.35f,true, 0.65f, 95, 0.12f,1.50f,0.35f,  90,180,270,0.22f,0.45f,true,true,  0.00f,0.05f,1.3f, 0.002f,0.35f,0.10f,0.18f),
    P("14 80s Hybrid Brass",  "Keys", 0,0,0.75f, 0,0,0.70f,  25,0,0.00f,0,0.60f,  1,0,0.45f,  1500, 3.0f,0.28f,true, 0.68f, 60, 0.05f,1.30f,0.40f, 150,300,450,0.32f,0.45f,true,false, 0.00f,0.00f,1.2f, 0.045f,0.55f,0.72f,0.45f),
    P("15 Jazz Organ Perc",   "Keys", 1,0,0.25f, 1,12,0.15f,  5,0,0.00f,0,0.88f,  8,12,0.35f, 3800, 2.0f,0.15f,false,0.22f, 55, 0.06f,1.35f,0.50f, 110,220,330,0.24f,0.55f,true,false, 0.00f,0.00f,1.3f, 0.003f,0.18f,0.90f,0.15f),
    P("16 Glassy Poly Keys",  "Keys", 2,0,0.45f, 3,0,0.35f,   8,0,0.15f,0,0.70f, 11,12,0.45f, 2100, 4.0f,0.25f,true, 0.55f, 75, 0.08f,1.15f,0.40f, 165,330,495,0.42f,0.35f,true,false, 0.00f,0.02f,1.0f, 0.006f,0.65f,0.35f,0.75f),
    P("17 Cathedral Pipe",    "Keys", 0,-12,0.40f,3,0,0.35f,  6,0,0.00f,0,0.85f,  6,12,0.55f, 3400, 3.5f,0.18f,false,0.15f, 45, 0.10f,1.20f,0.55f, 210,420,630,0.48f,0.50f,true,false, 0.00f,0.00f,1.0f, 0.035f,0.30f,0.92f,0.85f),
    P("18 Lo-Fi Dusty Keys",  "Keys", 1,0,0.50f, 2,0,0.40f,  12,0,0.10f,0,0.65f, 19,0,0.40f,  1600, 2.5f,0.22f,true, 0.40f,110, 0.10f,1.35f,0.65f, 175,350,525,0.40f,0.70f,true,false, 0.10f,0.14f,1.3f, 0.008f,0.70f,0.30f,0.65f),

    // =========================================================================
    // 19–26: BASSES (Tight Curtis 4-Pole Punch, Sub Weight & FM Bite)
    // =========================================================================
    P("19 Deep Curtis Sub",   "Bass", 0,-12,0.85f,1,-12,0.65f, 7,-12,0.00f,0,0.50f,0,0,0.15f,  420, 0.0f,0.28f,true, 0.55f, 25, 0.05f,1.45f,0.65f,   0,  0,  0,0.00f,0.50f,false,false,0.00f,0.00f,1.3f, 0.003f,0.32f,0.65f,0.16f),
    P("20 Metallic FM Bass",  "Bass", 3,-12,0.55f,0,-12,0.40f, 1,0,0.55f,0,0.80f,  0,12,0.45f, 950, 1.0f,0.35f,true, 0.72f, 30, 0.12f,1.60f,0.45f,  95,190,285,0.15f,0.50f,true,false, 0.00f,0.06f,1.5f, 0.002f,0.24f,0.35f,0.12f),
    P("21 Acid Squelch 303",  "Bass", 0,-12,0.90f,3,-12,0.30f, 1,-12,0.00f,0,0.35f,2,0,0.20f,  520, 0.5f,0.78f,true, 0.85f, 35, 0.22f,2.10f,0.30f, 115,230,345,0.22f,0.40f,true,true,  0.00f,0.04f,1.8f, 0.002f,0.22f,0.20f,0.10f),
    P("22 Hollow Garage Bass","Bass", 3,-12,0.70f,1,-12,0.50f, 2,-12,0.15f,0,0.75f,4,0,0.45f,  680, 1.2f,0.32f,true, 0.65f, 30, 0.08f,1.40f,0.50f,   0,  0,  0,0.00f,0.50f,false,false,0.00f,0.04f,1.3f, 0.003f,0.28f,0.40f,0.14f),
    P("23 Moogish Fat Saw",   "Bass", 0,-12,0.85f,0,-12,0.80f, 7,-12,0.00f,0,0.45f,1,0,0.25f,  600, 0.8f,0.40f,true, 0.70f, 28, 0.10f,1.75f,0.55f,   0,  0,  0,0.00f,0.50f,false,false,0.00f,0.00f,1.5f, 0.004f,0.35f,0.55f,0.18f),
    P("24 Slap Clav Bass",    "Bass", 3,-12,0.60f,0,0,0.25f,  24,-12,0.12f,0,0.85f,25,0,0.35f, 820, 1.5f,0.42f,true, 0.78f, 35, 0.15f,1.65f,0.40f,  80,160,240,0.14f,0.55f,true,false, 0.00f,0.05f,1.4f, 0.002f,0.20f,0.25f,0.12f),
    P("25 Distorted Reese",   "Bass", 0,-12,0.85f,0,-12,0.85f,28,-12,0.10f,0,0.55f,29,0,0.40f, 750, 3.5f,0.48f,true, 0.50f, 30, 0.28f,2.40f,0.35f,  75,150,225,0.20f,0.50f,true,false, 0.05f,0.08f,2.2f, 0.015f,0.45f,0.85f,0.25f),
    P("26 Plucky Synth Bass", "Bass", 0,-12,0.75f,3,-12,0.55f, 2,-12,0.00f,0,0.45f, 0,0,0.20f, 480, 1.0f,0.30f,true, 0.75f, 30, 0.06f,1.35f,0.50f, 125,250,375,0.18f,0.55f,true,true,  0.00f,0.00f,1.2f, 0.002f,0.19f,0.15f,0.11f),

    // =========================================================================
    // 27–34: LEADS & BRASS (Expressive, Cutting, Sync & Ring Mod)
    // =========================================================================
    P("27 Forge Crunch Lead", "Lead", 0,0,0.70f, 3,-12,0.55f, 27,0,0.00f,0.45f,0.65f,29,7,0.45f,1150,2.0f,0.72f,true, 0.75f, 70, 0.35f,2.80f,0.20f,  85,170,255,0.35f,0.40f,true,true,  0.18f,0.22f,2.3f, 0.005f,0.30f,0.85f,0.25f),
    P("28 Prophet Sync Lead", "Lead", 0,0,0.65f, 3,0,0.50f,   27,0,0.15f,0,0.85f,  1,12,0.35f, 1600, 2.2f,0.52f,true, 0.78f, 65, 0.18f,1.80f,0.35f, 140,280,420,0.34f,0.42f,true,true,  0.00f,0.04f,1.5f, 0.006f,0.38f,0.75f,0.28f),
    P("29 Singing Curtis",    "Lead", 0,0,0.80f, 2,0,0.65f,   26,0,0.00f,0,0.40f,  0,12,0.25f, 1400, 1.5f,0.45f,true, 0.55f, 55, 0.14f,1.55f,0.45f, 165,330,495,0.38f,0.48f,true,false, 0.00f,0.00f,1.3f, 0.012f,0.40f,0.88f,0.35f),
    P("30 Bell FM Solo",      "Lead", 1,0,0.30f, 0,0,0.25f,    8,0,0.42f,0,0.85f, 12,12,0.50f, 2600, 3.0f,0.28f,false,0.50f, 80, 0.10f,1.30f,0.35f, 150,300,450,0.42f,0.35f,true,true,  0.00f,0.02f,1.1f, 0.004f,0.55f,0.65f,0.45f),
    P("31 Nasal Oboe Reed",   "Lead", 3,0,0.55f, 1,0,0.30f,   26,0,0.08f,0,0.85f, 24,0,0.45f,  1850, 2.0f,0.38f,true, 0.45f, 95, 0.12f,1.40f,0.45f, 130,260,390,0.30f,0.50f,true,false, 0.00f,0.00f,1.2f, 0.020f,0.35f,0.82f,0.25f),
    P("32 Fifths Fusion Lead","Lead", 0,0,0.65f, 0,7,0.55f,   25,0,0.00f,0,0.50f,  1,7,0.40f,  1750, 3.5f,0.40f,true, 0.60f, 65, 0.16f,1.65f,0.40f, 155,310,465,0.36f,0.45f,true,false, 0.00f,0.00f,1.4f, 0.008f,0.32f,0.85f,0.30f),
    P("33 Scream Feedback",   "Lead", 0,0,0.65f, 3,0,0.55f,   28,0,0.20f,0.25f,0.60f,27,0,0.40f,1500,2.5f,0.65f,true, 0.65f, 75, 0.68f,2.30f,0.25f, 120,240,360,0.38f,0.40f,true,true,  0.06f,0.08f,1.9f, 0.006f,0.35f,0.90f,0.32f),
    P("34 Silk Flute Lead",   "Lead", 1,0,0.65f, 1,12,0.25f,  18,0,0.05f,0,0.55f, 23,12,0.35f, 2400, 2.5f,0.20f,false,0.28f,120, 0.08f,1.15f,0.55f, 180,360,540,0.44f,0.48f,true,false, 0.00f,0.00f,1.0f, 0.040f,0.35f,0.85f,0.42f),

    // =========================================================================
    // 35–42: PLUCKS, BELLS & TUNED FEEDBACK (Karplus-Strong & VS Glass)
    // =========================================================================
    P("35 Bowed Wire",        "Pluck",0,0,0.45f, 2,0,0.25f,    8,0,0.25f,0,0.65f, 14,7,0.30f,  2600, 2.5f,0.45f,true, 0.40f, 85, 0.82f,2.10f,0.22f,  95,210,340,0.42f,0.45f,true,true,  0.00f,0.00f,1.1f, 0.008f,0.65f,0.40f,0.85f),
    P("36 Music Box Chime",   "Pluck",1,0,0.20f, 1,12,0.15f,  15,12,0.12f,0,0.85f,11,12,0.55f, 4800, 4.5f,0.18f,false,0.35f,150, 0.08f,1.10f,0.30f, 160,320,480,0.48f,0.28f,true,true,  0.00f,0.02f,1.0f, 0.002f,0.60f,0.05f,0.95f),
    P("37 Tubular Bell",      "Pluck",1,0,0.25f, 0,0,0.15f,    9,0,0.30f,0,0.88f, 14,12,0.45f, 3600, 3.5f,0.25f,false,0.42f, 95, 0.20f,1.25f,0.32f, 200,400,600,0.52f,0.35f,true,false, 0.00f,0.03f,1.0f, 0.003f,1.10f,0.08f,1.40f),
    P("38 Plucked Harp",      "Pluck",2,0,0.45f, 1,0,0.35f,   10,0,0.08f,0,0.80f, 13,12,0.40f, 2800, 4.0f,0.22f,true, 0.58f, 80, 0.35f,1.25f,0.40f, 145,290,435,0.45f,0.38f,true,true,  0.00f,0.00f,1.0f, 0.003f,0.55f,0.06f,0.75f),
    P("39 Karplus Koto",      "Pluck",0,0,0.35f, 3,0,0.25f,   24,0,0.15f,0,0.70f,  8,12,0.35f, 3100, 2.0f,0.40f,true, 0.60f,110, 0.76f,1.85f,0.28f, 110,220,330,0.35f,0.42f,true,true,  0.00f,0.04f,1.1f, 0.002f,0.38f,0.05f,0.45f),
    P("40 Metallic Kalimb",   "Pluck",1,0,0.40f, 2,12,0.20f,  12,0,0.22f,0.15f,0.80f,15,12,0.40f,2900,3.0f,0.30f,false,0.48f, 90, 0.48f,1.45f,0.35f, 135,270,405,0.40f,0.40f,true,true,  0.00f,0.05f,1.0f, 0.002f,0.42f,0.04f,0.55f),
    P("41 Analog Mallet",     "Pluck",1,0,0.65f, 2,0,0.50f,    0,12,0.10f,0,0.45f, 8,0,0.35f,  1900, 2.5f,0.26f,true, 0.55f, 65, 0.12f,1.20f,0.45f, 150,300,450,0.38f,0.45f,true,false, 0.00f,0.00f,1.0f, 0.003f,0.34f,0.05f,0.40f),
    P("42 Glass Raindrop",    "Pluck",1,0,0.20f, 1,0,0.15f,   11,12,0.28f,0,0.82f,10,0,0.60f,  4200, 6.0f,0.32f,false,0.45f,130, 0.24f,1.20f,0.30f, 175,350,525,0.56f,0.30f,true,true,  0.00f,0.03f,1.0f, 0.003f,0.48f,0.06f,0.85f),

    // =========================================================================
    // 43–50: 4x16 SEQUENCES & ARPS (Berlin School, Polyrhythmic, Tempo-Synced)
    // =========================================================================
    P("43 Polymetric Pulse",  "Seq",  3,-12,0.65f,0,0,0.45f,  24,0,0.00f,0,0.70f,  1,12,0.35f, 950, 3.5f,0.52f,true, 0.60f, 50, 0.25f,1.60f,0.35f, 125,250,375,0.48f,0.28f,true,true,  0.08f,0.05f,1.4f, 0.004f,0.25f,0.65f,0.35f,
      SeqDest::PitchAll, 16, 1.0f, 0.002f, { 0,0,12,0, 7,0,10,7, 0,3,7,12, 10,7,3,0 }),
    P("44 Berlin Runner",     "Seq",  0,-12,0.80f,3,-12,0.50f, 1,0,0.00f,0,0.55f,  2,12,0.30f, 780, 2.5f,0.48f,true, 0.65f, 40, 0.14f,1.50f,0.42f, 187,375,562,0.45f,0.40f,true,true,  0.00f,0.03f,1.3f, 0.003f,0.22f,0.55f,0.28f,
      SeqDest::PitchAll,  8, 1.0f, 0.002f, { 0,12,7,10, 0,7,3,5 }),
    P("45 Filter Step Groov", "Seq",  0,0,0.65f, 3,0,0.55f,   25,0,0.05f,0,0.50f, 13,12,0.35f, 820, 4.0f,0.55f,true, 0.40f, 55, 0.15f,1.45f,0.40f, 125,250,375,0.44f,0.38f,true,false, 0.00f,0.04f,1.2f, 0.008f,0.45f,0.80f,0.50f,
      SeqDest::FilterCutoff, 16, 0.80f, 0.015f, { 0.1f,0.9f,0.3f,0.7f, 0.2f,1.0f,0.4f,0.6f, 0.1f,0.8f,0.5f,0.9f, 0.3f,0.7f,0.2f,0.5f }),
    P("46 12-Bit Arp Spark",  "Seq",  1,0,0.35f, 2,0,0.25f,    8,0,0.18f,0,0.80f, 11,12,0.55f,2200, 4.5f,0.30f,false,0.48f, 90, 0.10f,1.20f,0.35f, 125,250,375,0.52f,0.30f,true,true,  0.00f,0.04f,1.0f, 0.003f,0.30f,0.45f,0.45f,
      SeqDest::PitchAll, 12, 1.0f, 0.002f, { 0,4,7,11, 12,11,7,4, 0,7,12,16 }),
    P("47 Dub Ping-Pong Seq", "Seq",  3,-12,0.60f,1,0,0.40f,   4,0,0.00f,0,0.70f, 18,0,0.45f, 1100, 3.0f,0.42f,true, 0.50f, 75, 0.18f,1.40f,0.55f, 187,375,562,0.62f,0.60f,true,true,  0.04f,0.06f,1.3f, 0.005f,0.28f,0.50f,0.40f,
      SeqDest::DelayTap1Time, 8, 0.45f, 0.04f, { 0.0f,0.4f,0.2f,0.8f, 0.1f,0.6f,0.3f,0.9f }),
    P("48 Stereo Split Walk", "Seq",  0,0,0.55f, 0,0,0.50f,   20,0,0.12f,0,0.65f, 13,12,0.50f,1500, 2.0f,0.38f,true, 0.42f, 65, 0.12f,1.25f,0.45f, 160,320,480,0.50f,0.38f,true,false, 0.00f,0.00f,1.1f, 0.025f,0.60f,0.85f,0.75f,
      SeqDest::FilterSplit, 16, 0.90f, 0.05f, { -1.0f,-0.6f,-0.2f,0.2f, 0.6f,1.0f,0.6f,0.2f, -0.2f,-0.6f,-1.0f,-0.5f, 0.0f,0.5f,1.0f,0.0f }),
    P("49 Cyber Bassline",    "Seq",  0,-12,0.85f,3,-12,0.60f,27,-12,0.12f,0,0.65f,2,0,0.35f,  680, 1.5f,0.58f,true, 0.72f, 35, 0.22f,1.85f,0.35f, 125,250,375,0.32f,0.42f,true,true,  0.06f,0.08f,1.7f, 0.002f,0.20f,0.40f,0.18f,
      SeqDest::PitchAll, 16, 1.0f, 0.002f, { 0,0,0,12, 0,0,7,0, 0,10,0,7, 0,3,5,7 }),
    P("50 Evolver Finale",    "Seq",  0,-12,0.60f,3,0,0.50f,  13,0,0.20f,0,0.75f, 10,12,0.55f,1350, 5.5f,0.45f,true, 0.58f, 55, 0.30f,1.45f,0.40f, 187,375,562,0.56f,0.35f,true,false, 0.00f,0.04f,1.2f, 0.020f,0.55f,0.78f,1.20f,
      SeqDest::PitchAll, 16, 1.0f, 0.005f, { 0,7,12,14, 12,7,4,7, 0,7,12,16, 14,12,7,4 }),

    // =========================================================================
    // 51–62: MULTI-LANE POLYMETRIC SEQUENCES (2–4 Active Lanes Simultaneously)
    // =========================================================================
    WithSeq(
        P("51 Acid Hypno 16x11", "Seq", 0,-12,0.90f,3,-12,0.40f, 1,-12,0.00f,0,0.45f, 2,0,0.20f, 480, 1.5f,0.76f,true, 0.72f, 35, 0.25f,2.10f,0.28f, 125,250,375,0.42f,0.38f,true,true, 0.04f,0.06f,1.7f, 0.002f,0.20f,0.28f,0.12f),
        4.0,
        { SeqDest::PitchAll,     16, 1.0f,  0.002f, { 0,0,12,0, 3,0,7,10, 0,12,0,7, 5,3,0,12 } },
        { SeqDest::FilterCutoff, 11, 0.85f, 0.015f, { 0.1f,0.9f,0.2f,0.7f, 0.4f,1.0f,0.2f,0.8f, 0.3f,0.6f,0.95f } },
        { SeqDest::FilterRes,     7, 0.35f, 0.02f,  { 0.2f,0.8f,0.4f,1.0f, 0.3f,0.6f,0.9f } }
    ),
    WithSeq(
        P("52 Polyrhythm Bells", "Seq", 1,0,0.25f, 1,12,0.15f, 8,0,0.28f,0,0.82f, 10,12,0.58f, 2900, 4.0f,0.26f,false,0.45f,120, 0.14f,1.15f,0.30f, 165,330,495,0.54f,0.28f,true,true, 0.00f,0.02f,1.0f, 0.003f,0.52f,0.12f,0.85f),
        4.0,
        { SeqDest::PitchAll,      12, 1.0f,  0.002f, { 0,7,12,11, 4,9,14,7, 0,5,12,16 } },
        { SeqDest::FilterSplit,    7, 0.85f, 0.04f,  { 0.0f,0.8f,0.3f,1.0f, 0.2f,0.7f,0.5f } },
        { SeqDest::DelayTap1Time,  5, 0.30f, 0.05f,  { 0.1f,0.5f,0.8f,0.3f, 0.6f } }
    ),
    WithSeq(
        P("53 Karplus Pluck Seq", "Seq", 0,0,0.45f, 2,0,0.30f, 24,0,0.15f,0,0.72f, 8,12,0.40f, 2400, 2.5f,0.44f,true, 0.55f, 85, 0.72f,1.85f,0.25f, 125,250,375,0.46f,0.40f,true,true, 0.00f,0.03f,1.1f, 0.002f,0.35f,0.18f,0.45f),
        4.0,
        { SeqDest::PitchAll,    16, 1.0f,  0.002f, { 0,3,7,10, 7,3,0,5, 0,7,12,10, 7,5,3,0 } },
        { SeqDest::TunedFbAmt,   9, 0.38f, 0.03f,  { 0.2f,0.9f,0.5f,1.0f, 0.4f,0.8f,0.3f,0.7f, 0.6f } },
        { SeqDest::TunedFbFreq,  5, 0.40f, 0.04f,  { 0.0f,0.5f,0.25f,0.75f, 0.35f } }
    ),
    WithSeq(
        P("54 Synthwave Arp 80s", "Seq", 0,0,0.78f, 3,0,0.62f, 1,12,0.00f,0,0.48f, 13,0,0.40f, 1050, 3.8f,0.38f,true, 0.58f, 65, 0.10f,1.35f,0.45f, 187,375,562,0.52f,0.36f,true,true, 0.00f,0.02f,1.2f, 0.005f,0.32f,0.55f,0.42f),
        4.0,
        { SeqDest::PitchAll,     16, 1.0f,  0.002f, { 0,4,7,12, 7,4,0,4, 9,12,16,12, 7,4,7,11 } },
        { SeqDest::FilterCutoff,  8, 0.65f, 0.04f,  { 0.1f,0.3f,0.6f,0.9f, 1.0f,0.7f,0.4f,0.2f } },
        { SeqDest::FilterSplit,  16, 0.60f, 0.06f,  { 0.1f,0.2f,0.4f,0.6f, 0.8f,1.0f,0.8f,0.6f, 0.4f,0.2f,0.1f,0.3f, 0.5f,0.7f,0.9f,0.5f } }
    ),
    WithSeq(
        P("55 Industrial Glitch", "Seq", 0,-12,0.65f, 3,0,0.55f, 29,0,0.35f,0.42f,0.72f, 27,7,0.55f, 1200, 3.0f,0.62f,true, 0.65f, 80, 0.32f,2.40f,0.22f, 95,190,285,0.48f,0.42f,true,true, 0.22f,0.26f,2.1f, 0.002f,0.18f,0.52f,0.15f),
        4.0,
        { SeqDest::DriveHack,     7, 0.78f, 0.008f, { 0.0f,0.9f,0.2f,1.0f, 0.1f,0.7f,0.4f } },
        { SeqDest::Osc34Pitch,    5, 1.0f,  0.002f, { 0,7,12,5, 10 } },
        { SeqDest::FilterCutoff, 16, 0.75f, 0.01f,  { 0.9f,0.1f,0.8f,0.2f, 1.0f,0.1f,0.6f,0.3f, 0.9f,0.2f,0.7f,0.1f, 0.85f,0.3f,0.5f,0.1f } }
    ),
    WithSeq(
        P("56 Ambient Glass Drift", "Seq", 1,0,0.18f, 2,-12,0.22f, 13,0,0.16f,0,0.82f, 11,12,0.62f, 1850, 6.0f,0.28f,false,0.35f,110, 0.22f,1.15f,0.42f, 240,480,720,0.68f,0.32f,true,false, 0.00f,0.03f,1.0f, 0.35f,1.2f,0.88f,2.4f),
        2.0,
        { SeqDest::FilterSplit,   13, 0.80f, 0.08f,  { 0.1f,0.4f,0.8f,0.6f, 0.2f,0.9f,0.5f,0.3f, 0.7f,1.0f,0.4f,0.2f, 0.6f } },
        { SeqDest::WavetablePos,  11, 0.90f, 0.06f,  { 0.0f,0.2f,0.5f,0.8f, 1.0f,0.7f,0.4f,0.6f, 0.9f,0.3f,0.1f } },
        { SeqDest::DelayFeedback,  7, 0.35f, 0.10f,  { 0.2f,0.6f,0.9f,0.5f, 0.3f,0.8f,0.4f } }
    ),
    WithSeq(
        P("57 Detroit Chord Seq", "Seq", 0,0,0.50f, 3,0,0.45f, 4,0,0.00f,0,0.75f, 5,7,0.55f, 920, 3.2f,0.38f,true, 0.55f, 70, 0.14f,1.35f,0.48f, 187,375,562,0.58f,0.52f,true,true, 0.02f,0.06f,1.3f, 0.004f,0.30f,0.42f,0.35f),
        4.0,
        { SeqDest::PitchAll,      16, 1.0f,  0.002f, { 0,0,0,7, 0,0,3,0, 0,0,5,0, 0,7,10,7 } },
        { SeqDest::FilterCutoff,  12, 0.72f, 0.02f,  { 0.8f,0.2f,0.5f,0.9f, 0.1f,0.6f,0.3f,1.0f, 0.4f,0.7f,0.2f,0.85f } },
        { SeqDest::DelayTap2Time,  9, 0.32f, 0.05f,  { 0.1f,0.4f,0.7f,0.2f, 0.9f,0.5f,0.3f,0.6f, 0.8f } }
    ),
    WithSeq(
        P("58 FM Talking Bass", "Seq", 3,-12,0.60f, 0,-12,0.45f, 17,0,0.38f,0,0.82f, 21,0,0.50f, 780, 1.8f,0.48f,true, 0.68f, 40, 0.18f,1.75f,0.35f, 125,250,375,0.34f,0.45f,true,true, 0.05f,0.08f,1.5f, 0.002f,0.24f,0.38f,0.14f),
        4.0,
        { SeqDest::PitchAll,     16, 1.0f,  0.002f, { 0,0,12,0, 0,5,7,0, 0,10,0,7, 3,0,5,7 } },
        { SeqDest::WavetablePos, 11, 0.95f, 0.03f,  { 0.0f,0.8f,0.2f,1.0f, 0.4f,0.9f,0.1f,0.6f, 0.3f,0.7f,0.5f } },
        { SeqDest::FilterRes,     5, 0.38f, 0.02f,  { 0.2f,0.9f,0.4f,0.7f, 0.5f } }
    ),
    WithSeq(
        P("59 Modular Krell", "Seq", 2,0,0.42f, 3,0,0.38f, 14,0,0.32f,0.18f,0.70f, 12,12,0.55f, 1600, 5.5f,0.52f,true, 0.50f, 75, 0.48f,1.65f,0.30f, 175,350,525,0.60f,0.35f,true,true, 0.04f,0.06f,1.3f, 0.015f,0.55f,0.68f,0.95f),
        4.0,
        { SeqDest::Osc12Pitch,   13, 1.0f,  0.008f, { 0,7,12,4, 9,2,11,5, 0,10,3,8, 6 } },
        { SeqDest::Osc34Pitch,   11, 1.0f,  0.010f, { 12,5,0,9, 4,11,2,7, 10,3,6 } },
        { SeqDest::FilterCutoff,  7, 0.85f, 0.025f, { 0.1f,0.9f,0.3f,1.0f, 0.2f,0.7f,0.5f } },
        { SeqDest::TunedFbFreq,   5, 0.65f, 0.04f,  { 0.0f,0.6f,0.2f,0.9f, 0.4f } }
    ),
    WithSeq(
        P("60 Trance Gate Pad", "Seq", 0,0,0.70f, 0,7,0.45f, 20,0,0.10f,0,0.65f, 13,12,0.55f, 650, 4.5f,0.34f,true, 0.35f, 80, 0.08f,1.20f,0.45f, 187,375,562,0.54f,0.35f,true,true, 0.00f,0.02f,1.1f, 0.008f,0.40f,0.88f,0.85f),
        4.0,
        { SeqDest::FilterCutoff, 16, 0.92f, 0.008f, { 1.0f,0.0f,1.0f,0.0f, 0.85f,0.15f,1.0f,0.0f, 1.0f,0.2f,0.0f,1.0f, 0.9f,0.0f,0.7f,0.3f } },
        { SeqDest::FilterSplit,   8, 0.72f, 0.03f,  { 0.0f,1.0f,0.2f,0.8f, 0.1f,0.9f,0.4f,0.6f } }
    ),
    WithSeq(
        P("61 Dub Techno Echo", "Seq", 3,-12,0.55f, 1,0,0.42f, 4,0,0.00f,0,0.72f, 18,0,0.48f, 860, 3.8f,0.44f,true, 0.48f, 90, 0.20f,1.40f,0.58f, 187,375,562,0.72f,0.68f,true,true, 0.06f,0.08f,1.3f, 0.004f,0.28f,0.36f,0.45f),
        4.0,
        { SeqDest::FilterCutoff,  16, 0.78f, 0.02f,  { 0.9f,0.1f,0.1f,0.7f, 0.1f,0.1f,0.8f,0.2f, 0.1f,0.6f,0.1f,0.9f, 0.2f,0.1f,0.5f,0.1f } },
        { SeqDest::DelayTap1Time, 11, 0.42f, 0.05f,  { 0.0f,0.5f,0.2f,0.8f, 0.1f,0.6f,0.3f,0.9f, 0.4f,0.7f,0.2f } },
        { SeqDest::DelayFeedback,  7, 0.30f, 0.06f,  { 0.2f,0.7f,0.4f,0.9f, 0.3f,0.8f,0.5f } }
    ),
    WithSeq(
        P("62 Evolver Chaos 4L", "Seq", 0,-12,0.68f, 3,0,0.52f, 27,0,0.22f,0.18f,0.75f, 13,12,0.55f, 1100, 4.5f,0.56f,true, 0.62f, 60, 0.35f,1.75f,0.32f, 125,250,375,0.55f,0.36f,true,true, 0.08f,0.10f,1.5f, 0.004f,0.32f,0.68f,0.55f),
        4.0,
        { SeqDest::PitchAll,     16, 1.0f,  0.002f, { 0,7,12,3, 10,5,0,12, 7,3,10,14, 12,7,5,0 } },
        { SeqDest::FilterSplit,  13, 0.90f, 0.04f,  { 0.1f,0.9f,0.3f,0.7f, 0.0f,1.0f,0.5f,0.2f, 0.8f,0.4f,0.6f,0.95f, 0.15f } },
        { SeqDest::WavetablePos, 11, 0.92f, 0.03f,  { 0.0f,0.3f,0.6f,0.9f, 1.0f,0.7f,0.4f,0.1f, 0.5f,0.8f,0.2f } },
        { SeqDest::DriveHack,     7, 0.52f, 0.01f,  { 0.0f,0.3f,0.1f,0.9f, 0.2f,0.7f,0.4f } }
    )
}};

} // namespace sfal::presets
