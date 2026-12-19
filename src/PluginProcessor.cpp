#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "dsp/PresetLoader.h"

namespace {

const juce::StringArray kVoiceModes  { "Poly 8", "Poly 16", "4-Voice Combo" };
const juce::StringArray kAnalogWaves { "Saw", "Triangle", "Saw+Tri", "Pulse" };

juce::StringArray makeDigitalTableNames()
{
    juce::StringArray names;
    for (auto sv : dsp::ProphetVSWavetables::kTableNames)
        names.add(juce::String::fromUTF8(sv.data(), static_cast<int>(sv.size())));
    return names;
}

const juce::StringArray kDigitalTbls = makeDigitalTableNames();
const juce::StringArray kLfoShapes   { "Triangle", "Saw", "RevSaw", "Square", "S&H" };
const juce::StringArray kModSources  {
    "Off", "LFO 1", "LFO 2", "LFO 3", "LFO 4",
    "Flt Env", "VCA Env", "Velocity", "Mod Wheel", "Aftertouch", "Keytrack"
};
const juce::StringArray kModDests    {
    "Off", "Pitch All", "Osc 1/2 Pitch", "Osc 3/4 Pitch",
    "Osc 1/2 PW", "Osc 3 FM", "Osc 3 Ring",
    "Filter Cutoff", "Filter Split", "Filter Res",
    "Tuned FB Freq", "Tuned FB Amt",
    "Delay Tap 1", "Delay Tap 2", "Delay Tap 3", "Delay FB",
    "Dirt Decimate", "Dirt Hack", "Dirt Drive", "VCA Level"
};
const juce::StringArray kSeqDests    {
    "Off", "Pitch All", "Osc 1/2 Pitch", "Osc 3/4 Pitch",
    "Wavetable Pos", "Filter Cutoff", "Filter Split", "Filter Res",
    "Tuned FB Freq", "Tuned FB Amt",
    "Delay Tap 1", "Delay Tap 2", "Delay Tap 3", "Delay FB", "Drive / Hack"
};

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout EvolutionPolyAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    auto push = [&](std::unique_ptr<juce::RangedAudioParameter> p) {
        params.push_back(std::move(p));
    };

    using APF = juce::AudioParameterFloat;
    using API = juce::AudioParameterInt;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    using NR  = juce::NormalisableRange<float>;

    // Global
    push(std::make_unique<APC>(juce::ParameterID{"voice_mode", 1},        "Voice Mode", kVoiceModes, 0));
    push(std::make_unique<APB>(juce::ParameterID{"combo_multichannel", 1},"Combo Multi-Ch", false));
    push(std::make_unique<APF>(juce::ParameterID{"master_gain", 1},       "Master Gain", NR(0.0f, 1.0f, 0.001f), 0.5f));
    push(std::make_unique<APF>(juce::ParameterID{"glide_time", 1},        "Glide", NR(0.0f, 1.5f, 0.001f, 0.4f), 0.0f));
    push(std::make_unique<APF>(juce::ParameterID{"analog_slop", 1},       "Analog Slop", NR(0.0f, 1.0f, 0.001f), 0.15f));

    // Analog Osc 1 & 2
    for (int i = 1; i <= 2; ++i) {
        const juce::String p = "osc" + juce::String(i) + "_";
        const juce::String n = "Osc " + juce::String(i) + " ";
        push(std::make_unique<APC>(juce::ParameterID{p + "wave", 1},  n + "Wave",  kAnalogWaves, i == 1 ? 0 : 3));
        push(std::make_unique<APF>(juce::ParameterID{p + "semi", 1},  n + "Semi",  NR(-24.0f, 24.0f, 1.0f), 0.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "fine", 1},  n + "Fine",  NR(-100.0f, 100.0f, 0.1f), i == 1 ? 0.0f : 6.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "pw", 1},    n + "PW",    NR(0.05f, 0.95f, 0.001f), 0.5f));
        push(std::make_unique<APF>(juce::ParameterID{p + "level", 1}, n + "Level", NR(0.0f, 1.0f, 0.001f), i == 1 ? 0.7f : 0.55f));
    }

    // Digital Osc 3 & 4
    for (int i = 3; i <= 4; ++i) {
        const juce::String p = "osc" + juce::String(i) + "_";
        const juce::String n = "Osc " + juce::String(i) + " ";
        push(std::make_unique<APC>(juce::ParameterID{p + "table", 1}, n + "Table", kDigitalTbls, i == 3 ? 13 : 10));
        push(std::make_unique<APF>(juce::ParameterID{p + "semi", 1},  n + "Semi",  NR(-24.0f, 24.0f, 1.0f), i == 3 ? 0.0f : 12.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "fine", 1},  n + "Fine",  NR(-100.0f, 100.0f, 0.1f), i == 3 ? -5.0f : 5.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "fm", 1},    n + "FM",    NR(0.0f, 1.0f, 0.001f), 0.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "ring", 1},  n + "Ring",  NR(0.0f, 1.0f, 0.001f), 0.0f));
        push(std::make_unique<APF>(juce::ParameterID{p + "level", 1}, n + "Level", NR(0.0f, 1.0f, 0.001f), i == 3 ? 0.35f : 0.25f));
    }

    // Stereo Curtis Filter + Digital HPF
    push(std::make_unique<APF>(juce::ParameterID{"flt_cutoff", 1},   "Filter Cutoff", NR(30.0f, 18000.0f, 0.1f, 0.28f), 2600.0f));
    push(std::make_unique<APF>(juce::ParameterID{"flt_split", 1},    "Filter Split",  NR(-12.0f, 12.0f, 0.01f), 3.0f));
    push(std::make_unique<APF>(juce::ParameterID{"flt_res", 1},      "Filter Res",    NR(0.0f, 1.0f, 0.001f), 0.28f));
    push(std::make_unique<APB>(juce::ParameterID{"flt_4pole", 1},    "4-Pole",        true));
    push(std::make_unique<APF>(juce::ParameterID{"flt_env_amt", 1},  "Filter Env",    NR(-1.0f, 1.0f, 0.001f), 0.45f));
    push(std::make_unique<APF>(juce::ParameterID{"flt_keytrack", 1}, "Keytrack",      NR(0.0f, 1.0f, 0.001f), 0.4f));
    push(std::make_unique<APF>(juce::ParameterID{"hpf_cutoff", 1},   "HPF Cutoff",    NR(20.0f, 8000.0f, 0.1f, 0.3f), 20.0f));

    // Tuned Feedback
    push(std::make_unique<APF>(juce::ParameterID{"fb_freq", 1},    "FB Freq",    NR(30.0f, 2000.0f, 0.1f, 0.3f), 110.0f));
    push(std::make_unique<APF>(juce::ParameterID{"fb_amt", 1},     "FB Amount",  NR(0.0f, 0.95f, 0.001f), 0.0f));
    push(std::make_unique<APF>(juce::ParameterID{"fb_drive", 1},   "Pre Drive",  NR(0.0f, 1.0f, 0.001f), 0.15f));
    push(std::make_unique<APF>(juce::ParameterID{"fb_damping", 1}, "FB Damping", NR(400.0f, 16000.0f, 1.0f, 0.35f), 6500.0f));

    // 3 Envelopes (1=Filter, 2=VCA, 3=Aux)
    const char* envNames[3] = { "Flt Env ", "VCA Env ", "Aux Env " };
    const float envDefA[3]  = { 0.02f, 0.015f, 0.05f };
    const float envDefD[3]  = { 0.45f, 0.3f,   0.5f  };
    const float envDefS[3]  = { 0.35f, 0.85f,  0.0f  };
    const float envDefR[3]  = { 0.6f,  0.55f,  0.4f  };
    for (int e = 0; e < 3; ++e) {
        const juce::String p = "env" + juce::String(e + 1) + "_";
        const juce::String n = envNames[e];
        push(std::make_unique<APF>(juce::ParameterID{p + "a", 1}, n + "A", NR(0.001f, 5.0f, 0.001f, 0.35f), envDefA[e]));
        push(std::make_unique<APF>(juce::ParameterID{p + "d", 1}, n + "D", NR(0.002f, 5.0f, 0.001f, 0.35f), envDefD[e]));
        push(std::make_unique<APF>(juce::ParameterID{p + "s", 1}, n + "S", NR(0.0f, 1.0f, 0.001f), envDefS[e]));
        push(std::make_unique<APF>(juce::ParameterID{p + "r", 1}, n + "R", NR(0.005f, 6.0f, 0.001f, 0.35f), envDefR[e]));
    }

    // 4 LFOs (shape, rate, sync, div, keysync, amt, dest)
    for (int l = 1; l <= 4; ++l) {
        const juce::String p = "lfo" + juce::String(l) + "_";
        const juce::String n = "LFO " + juce::String(l) + " ";
        push(std::make_unique<APC>(juce::ParameterID{p + "shape", 1},   n + "Shape",   kLfoShapes, 0));
        push(std::make_unique<APF>(juce::ParameterID{p + "rate", 1},    n + "Rate",    NR(0.05f, 20.0f, 0.01f, 0.4f), l == 1 ? 0.5f : 2.0f));
        push(std::make_unique<APB>(juce::ParameterID{p + "sync", 1},    n + "Sync",    false));
        push(std::make_unique<APF>(juce::ParameterID{p + "div", 1},     n + "Div",     NR(0.125f, 8.0f, 0.125f, 0.5f), 1.0f));
        push(std::make_unique<APB>(juce::ParameterID{p + "keysync", 1}, n + "KeySync", true));
        push(std::make_unique<APF>(juce::ParameterID{p + "amt", 1},     n + "Amount",  NR(-1.0f, 1.0f, 0.001f), l == 1 ? 0.15f : 0.0f));
        push(std::make_unique<APC>(juce::ParameterID{p + "dest", 1},    n + "Dest",    kModDests, l == 1 ? 7 : 0)); // Filter Cutoff
    }

    // 3-Tap Stereo Ping-Pong Delay
    const float defTimes[3] = { 0.18f, 0.37f, 0.56f };
    const float defLvls[3]  = { 0.25f, 0.18f, 0.12f };
    for (int t = 1; t <= 3; ++t) {
        const juce::String p = "dly_t" + juce::String(t) + "_";
        push(std::make_unique<APF>(juce::ParameterID{p + "time", 1}, "Delay T" + juce::String(t) + " Time", NR(0.01f, 1.2f, 0.001f, 0.5f), defTimes[t - 1]));
        push(std::make_unique<APF>(juce::ParameterID{p + "lvl", 1},  "Delay T" + juce::String(t) + " Lvl",  NR(0.0f, 1.0f, 0.001f), defLvls[t - 1]));
    }
    push(std::make_unique<APF>(juce::ParameterID{"dly_fb", 1},       "Delay FB",      NR(0.0f, 0.95f, 0.001f), 0.32f));
    push(std::make_unique<APF>(juce::ParameterID{"dly_damp", 1},     "Delay Damp",    NR(400.0f, 16000.0f, 1.0f, 0.35f), 5500.0f));
    push(std::make_unique<APB>(juce::ParameterID{"dly_pingpong", 1}, "Ping-Pong",     true));
    push(std::make_unique<APB>(juce::ParameterID{"dly_hard_pp", 1},  "Hard Input PP", false));

    // Output Dirt
    push(std::make_unique<APF>(juce::ParameterID{"dirt_decimate", 1}, "Decimate",  NR(0.0f, 1.0f, 0.001f), 0.0f));
    push(std::make_unique<APF>(juce::ParameterID{"dirt_hack", 1},     "Hack Bits", NR(0.0f, 1.0f, 0.001f), 0.0f));
    push(std::make_unique<APF>(juce::ParameterID{"dirt_drive", 1},    "Drive",     NR(0.0f, 1.0f, 0.001f), 0.0f));

    // 4x16 Sequencer
    push(std::make_unique<APF>(juce::ParameterID{"seq_bpm_div", 1}, "Seq Div", NR(1.0f, 8.0f, 1.0f), 4.0f));
    for (int lane = 1; lane <= 4; ++lane) {
        const juce::String lp = "seq_lane" + juce::String(lane) + "_";
        const juce::String ln = "Seq L" + juce::String(lane) + " ";
        push(std::make_unique<APC>(juce::ParameterID{lp + "dest", 1},  ln + "Dest",   kSeqDests, 0));
        push(std::make_unique<API>(juce::ParameterID{lp + "len", 1},   ln + "Length", 1, 16, 16));
        push(std::make_unique<APF>(juce::ParameterID{lp + "depth", 1}, ln + "Depth",  NR(-1.0f, 1.0f, 0.001f), 0.0f));
        push(std::make_unique<APF>(juce::ParameterID{lp + "slew", 1},  ln + "Slew",   NR(0.001f, 0.25f, 0.001f, 0.5f), 0.02f));
        for (int st = 0; st < 16; ++st) {
            const float defVal = 0.2f + 0.6f * (static_cast<float>(st % 4) / 3.0f);
            push(std::make_unique<APF>(juce::ParameterID{lp + "step" + juce::String(st), 1},
                                       ln + "Step " + juce::String(st + 1),
                                       NR(0.0f, 1.0f, 0.001f), defVal));
            push(std::make_unique<APB>(juce::ParameterID{lp + "rest" + juce::String(st), 1},
                                       ln + "Rest " + juce::String(st + 1), false));
        }
    }

    // 8-Slot Mod Matrix
    for (int m = 1; m <= 8; ++m) {
        const juce::String mp = "mod" + juce::String(m) + "_";
        const juce::String mn = "Mod " + juce::String(m) + " ";
        push(std::make_unique<APC>(juce::ParameterID{mp + "src", 1},  mn + "Src",    kModSources, 0));
        push(std::make_unique<APC>(juce::ParameterID{mp + "dest", 1}, mn + "Dest",   kModDests, 0));
        push(std::make_unique<APF>(juce::ParameterID{mp + "amt", 1},  mn + "Amount", NR(-1.0f, 1.0f, 0.001f), 0.0f));
    }

    // 4-Part Split & Layer Performance Zones (part1_..part4_)
    const juce::StringArray kMidiChannels {
        "Omni", "Ch 1", "Ch 2", "Ch 3", "Ch 4", "Ch 5", "Ch 6", "Ch 7", "Ch 8",
        "Ch 9", "Ch 10", "Ch 11", "Ch 12", "Ch 13", "Ch 14", "Ch 15", "Ch 16"
    };
    const juce::StringArray kMidiOutChannels {
        "Off", "Ch 1", "Ch 2", "Ch 3", "Ch 4", "Ch 5", "Ch 6", "Ch 7", "Ch 8",
        "Ch 9", "Ch 10", "Ch 11", "Ch 12", "Ch 13", "Ch 14", "Ch 15", "Ch 16"
    };
    const std::array<float, 4> kDefaultPartPans { -0.45f, -0.15f, 0.15f, 0.45f };
    for (int pt = 1; pt <= 4; ++pt) {
        const juce::String pp = "part" + juce::String(pt) + "_";
        const juce::String pn = "Part " + juce::String(pt) + " ";
        push(std::make_unique<APB>(juce::ParameterID{pp + "enabled", 1},   pn + "Enabled",   true));
        push(std::make_unique<APB>(juce::ParameterID{pp + "local", 1},     pn + "Local Ctrl",true));
        push(std::make_unique<APB>(juce::ParameterID{pp + "seq_en", 1},    pn + "Seq En",    true));
        push(std::make_unique<API>(juce::ParameterID{pp + "key_lo", 1},    pn + "Key Lo",    0, 127, 0));
        push(std::make_unique<API>(juce::ParameterID{pp + "key_hi", 1},    pn + "Key Hi",    0, 127, 127));
        push(std::make_unique<API>(juce::ParameterID{pp + "vel_lo", 1},    pn + "Vel Lo",    1, 127, 1));
        push(std::make_unique<API>(juce::ParameterID{pp + "vel_hi", 1},    pn + "Vel Hi",    1, 127, 127));
        push(std::make_unique<API>(juce::ParameterID{pp + "transpose", 1}, pn + "Transpose", -24, 24, 0));
        push(std::make_unique<APF>(juce::ParameterID{pp + "level", 1},     pn + "Level",     NR(0.0f, 1.0f, 0.001f), 0.85f));
        push(std::make_unique<APF>(juce::ParameterID{pp + "pan", 1},       pn + "Pan",       NR(-1.0f, 1.0f, 0.001f), kDefaultPartPans[static_cast<std::size_t>(pt - 1)]));
        push(std::make_unique<APC>(juce::ParameterID{pp + "midi_ch", 1},   pn + "MIDI In",   kMidiChannels, 0));
        push(std::make_unique<APC>(juce::ParameterID{pp + "midi_out", 1},  pn + "MIDI Out",  kMidiOutChannels, 0));
    }

    return { params.begin(), params.end() };
}

EvolutionPolyAudioProcessor::EvolutionPolyAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    wavetables.generateAll();
    cacheParameterPointers();
    initializeComboParts();
    applyPreset(0);
    licenseManager.initialize();
}

EvolutionPolyAudioProcessor::~EvolutionPolyAudioProcessor()
{
    if (aliveFlag)
        aliveFlag->store(false, std::memory_order_release);
}

void EvolutionPolyAudioProcessor::cacheParameterPointers()
{
    auto get = [this](const juce::String& id) {
        return apvts.getRawParameterValue(id);
    };

    cp.voiceMode    = get("voice_mode");
    cp.comboMultiCh = get("combo_multichannel");
    cp.masterGain   = get("master_gain");
    cp.glideTime    = get("glide_time");
    cp.analogSlop   = get("analog_slop");

    for (int i = 0; i < 2; ++i) {
        const juce::String p = "osc" + juce::String(i + 1) + "_";
        cp.oscWave[static_cast<std::size_t>(i)]  = get(p + "wave");
        cp.oscSemi[static_cast<std::size_t>(i)]  = get(p + "semi");
        cp.oscFine[static_cast<std::size_t>(i)]  = get(p + "fine");
        cp.oscPW[static_cast<std::size_t>(i)]    = get(p + "pw");
        cp.oscLevel[static_cast<std::size_t>(i)] = get(p + "level");
    }
    for (int i = 0; i < 2; ++i) {
        const juce::String p = "osc" + juce::String(i + 3) + "_";
        cp.digTable[static_cast<std::size_t>(i)] = get(p + "table");
        cp.digSemi[static_cast<std::size_t>(i)]  = get(p + "semi");
        cp.digFine[static_cast<std::size_t>(i)]  = get(p + "fine");
        cp.digFM[static_cast<std::size_t>(i)]    = get(p + "fm");
        cp.digRing[static_cast<std::size_t>(i)]  = get(p + "ring");
        cp.digLevel[static_cast<std::size_t>(i)] = get(p + "level");
    }

    cp.fltCutoff   = get("flt_cutoff");
    cp.fltSplit    = get("flt_split");
    cp.fltRes      = get("flt_res");
    cp.flt4Pole    = get("flt_4pole");
    cp.fltEnvAmt   = get("flt_env_amt");
    cp.fltKeytrack = get("flt_keytrack");
    cp.hpfCutoff   = get("hpf_cutoff");

    cp.fbFreq    = get("fb_freq");
    cp.fbAmt     = get("fb_amt");
    cp.fbDrive   = get("fb_drive");
    cp.fbDamping = get("fb_damping");

    for (int e = 0; e < 3; ++e) {
        const juce::String p = "env" + juce::String(e + 1) + "_";
        cp.env[static_cast<std::size_t>(e)][0] = get(p + "a");
        cp.env[static_cast<std::size_t>(e)][1] = get(p + "d");
        cp.env[static_cast<std::size_t>(e)][2] = get(p + "s");
        cp.env[static_cast<std::size_t>(e)][3] = get(p + "r");
    }

    for (int l = 0; l < 4; ++l) {
        const juce::String p = "lfo" + juce::String(l + 1) + "_";
        auto& lp = cp.lfo[static_cast<std::size_t>(l)];
        lp.rate    = get(p + "rate");
        lp.shape   = get(p + "shape");
        lp.sync    = get(p + "sync");
        lp.div     = get(p + "div");
        lp.keySync = get(p + "keysync");
        lp.amt     = get(p + "amt");
        lp.dest    = get(p + "dest");
    }

    for (int t = 0; t < 3; ++t) {
        const juce::String p = "dly_t" + juce::String(t + 1) + "_";
        cp.dlyTime[static_cast<std::size_t>(t)] = get(p + "time");
        cp.dlyLvl[static_cast<std::size_t>(t)]  = get(p + "lvl");
    }
    cp.dlyFb       = get("dly_fb");
    cp.dlyDamp     = get("dly_damp");
    cp.dlyPingPong = get("dly_pingpong");
    cp.dlyHardPP   = get("dly_hard_pp");

    cp.dirtDecimate = get("dirt_decimate");
    cp.dirtHack     = get("dirt_hack");
    cp.dirtDrive    = get("dirt_drive");

    cp.seqBpmDiv = get("seq_bpm_div");
    for (int lane = 0; lane < 4; ++lane) {
        const juce::String p = "seq_lane" + juce::String(lane + 1) + "_";
        auto& dst = cp.seqLanes[static_cast<std::size_t>(lane)];
        dst.dest  = get(p + "dest");
        dst.len   = get(p + "len");
        dst.depth = get(p + "depth");
        dst.slew  = get(p + "slew");
        for (int st = 0; st < 16; ++st) {
            dst.steps[static_cast<std::size_t>(st)] = get(p + "step" + juce::String(st));
            dst.rests[static_cast<std::size_t>(st)] = get(p + "rest" + juce::String(st));
        }
    }

    for (int m = 0; m < 8; ++m) {
        const juce::String p = "mod" + juce::String(m + 1) + "_";
        cp.modMatrix[static_cast<std::size_t>(m)].src  = get(p + "src");
        cp.modMatrix[static_cast<std::size_t>(m)].dest = get(p + "dest");
        cp.modMatrix[static_cast<std::size_t>(m)].amt  = get(p + "amt");
    }

    for (int pt = 0; pt < kNumComboParts; ++pt) {
        const juce::String p = "part" + juce::String(pt + 1) + "_";
        auto& dst = cp.parts[static_cast<std::size_t>(pt)];
        dst.enabled   = get(p + "enabled");
        dst.localCtrl = get(p + "local");
        dst.seqEn     = get(p + "seq_en");
        dst.keyLo     = get(p + "key_lo");
        dst.keyHi     = get(p + "key_hi");
        dst.velLo     = get(p + "vel_lo");
        dst.velHi     = get(p + "vel_hi");
        dst.transpose = get(p + "transpose");
        dst.level     = get(p + "level");
        dst.pan       = get(p + "pan");
        dst.midiCh    = get(p + "midi_ch");
        dst.midiOutCh = get(p + "midi_out");
    }
    voiceRawNote.fill(-1);
    voiceChannel.fill(0);
}

void EvolutionPolyAudioProcessor::initializeComboParts()
{
    // Pre-load Parts A-D with 4 contrasting patches from the 50-preset bank
    const std::array<int, kNumComboParts> partPresets { 18, 34, 0, 26 }; // Deep Curtis Sub, Bowed Wire, Glass Horizon, Forge Crunch Lead
    for (int i = 0; i < kNumComboParts; ++i) {
        const int presetIdx = partPresets[static_cast<std::size_t>(i)];
        comboPartPresetIndex[static_cast<std::size_t>(i)] = presetIdx;
        sfal::presets::applyPresetOnMessageThread(apvts, sfal::presets::kFactoryPresets50[static_cast<std::size_t>(presetIdx)]);
        comboPartStates[static_cast<std::size_t>(i)] = apvts.copyState();
        snapshotVoiceParams(comboVoiceParamsBuffers[0][static_cast<std::size_t>(i)], 120.0);
        comboVoiceParamsBuffers[1][static_cast<std::size_t>(i)] = comboVoiceParamsBuffers[0][static_cast<std::size_t>(i)];
    }
    comboReadBufferIdx.store(0, std::memory_order_release);
    activeComboPart.store(0, std::memory_order_relaxed);
    apvts.replaceState(comboPartStates[0].createCopy());
}

void EvolutionPolyAudioProcessor::selectComboPart(int partIndex)
{
    const int next = std::clamp(partIndex, 0, kNumComboParts - 1);
    const int prev = activeComboPart.load(std::memory_order_relaxed);
    if (next == prev) return;

    // Preserve global mode, master gain, and Split/Layer zone matrix across part switches
    const float savedMode    = cp.voiceMode    ? cp.voiceMode->load(std::memory_order_relaxed)    : 2.0f;
    const float savedMultiCh = cp.comboMultiCh ? cp.comboMultiCh->load(std::memory_order_relaxed) : 0.0f;
    const float savedGain    = cp.masterGain   ? cp.masterGain->load(std::memory_order_relaxed)   : 0.5f;
    syncSplitLayerMatrix();
    const auto savedZones = splitLayerMatrix;

    // Save current APVTS into previous part slot and refresh its cached DSP snapshot in write buffer
    comboPartStates[static_cast<std::size_t>(prev)] = apvts.copyState();
    const int writeIdx = 1 - comboReadBufferIdx.load(std::memory_order_acquire);
    comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)] = comboVoiceParamsBuffers[static_cast<std::size_t>(1 - writeIdx)];
    snapshotVoiceParams(comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)][static_cast<std::size_t>(prev)], lastBpm.load(std::memory_order_relaxed));

    // Switch active part index and load target ValueTree into APVTS
    activeComboPart.store(next, std::memory_order_relaxed);
    if (comboPartStates[static_cast<std::size_t>(next)].isValid())
        apvts.replaceState(comboPartStates[static_cast<std::size_t>(next)].createCopy());

    // Re-apply preserved globals and Split/Layer zones
    if (auto* p = apvts.getParameter("voice_mode"))         p->setValueNotifyingHost(p->convertTo0to1(savedMode));
    if (auto* p = apvts.getParameter("combo_multichannel")) p->setValueNotifyingHost(p->convertTo0to1(savedMultiCh));
    if (auto* p = apvts.getParameter("master_gain"))        p->setValueNotifyingHost(p->convertTo0to1(savedGain));
    applySplitMatrixToAPVTS(savedZones);

    snapshotVoiceParams(comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)][static_cast<std::size_t>(next)], lastBpm.load(std::memory_order_relaxed));
    comboReadBufferIdx.store(writeIdx, std::memory_order_release);
}

void EvolutionPolyAudioProcessor::setComboPartPreset(int partIndex, int presetIndex)
{
    const int pt = std::clamp(partIndex, 0, kNumComboParts - 1);
    const int pr = std::clamp(presetIndex, 0, static_cast<int>(sfal::presets::kFactoryPresets50.size()) - 1);
    comboPartPresetIndex[static_cast<std::size_t>(pt)] = pr;

    const int curActive = activeComboPart.load(std::memory_order_relaxed);
    const float savedMode    = cp.voiceMode    ? cp.voiceMode->load(std::memory_order_relaxed)    : 0.0f;
    const float savedMultiCh = cp.comboMultiCh ? cp.comboMultiCh->load(std::memory_order_relaxed) : 0.0f;
    const float savedGain    = cp.masterGain   ? cp.masterGain->load(std::memory_order_relaxed)   : 0.5f;
    syncSplitLayerMatrix();
    const auto savedZones = splitLayerMatrix;

    const int writeIdx = 1 - comboReadBufferIdx.load(std::memory_order_acquire);
    comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)] = comboVoiceParamsBuffers[static_cast<std::size_t>(1 - writeIdx)];

    if (pt == curActive) {
        sfal::presets::applyPresetOnMessageThread(apvts, sfal::presets::kFactoryPresets50[static_cast<std::size_t>(pr)]);
        comboPartStates[static_cast<std::size_t>(pt)] = apvts.copyState();
        snapshotVoiceParams(comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)][static_cast<std::size_t>(pt)], lastBpm.load(std::memory_order_relaxed));
    } else {
        // Save current active APVTS, temporarily load target preset, snapshot into part slot, then restore active part
        const auto savedActiveTree = apvts.copyState();
        sfal::presets::applyPresetOnMessageThread(apvts, sfal::presets::kFactoryPresets50[static_cast<std::size_t>(pr)]);
        comboPartStates[static_cast<std::size_t>(pt)] = apvts.copyState();
        snapshotVoiceParams(comboVoiceParamsBuffers[static_cast<std::size_t>(writeIdx)][static_cast<std::size_t>(pt)], lastBpm.load(std::memory_order_relaxed));
        apvts.replaceState(savedActiveTree);
    }

    // Re-apply preserved globals and Split/Layer zones
    if (auto* p = apvts.getParameter("voice_mode"))         p->setValueNotifyingHost(p->convertTo0to1(savedMode));
    if (auto* p = apvts.getParameter("combo_multichannel")) p->setValueNotifyingHost(p->convertTo0to1(savedMultiCh));
    if (auto* p = apvts.getParameter("master_gain"))        p->setValueNotifyingHost(p->convertTo0to1(savedGain));
    applySplitMatrixToAPVTS(savedZones);
    comboReadBufferIdx.store(writeIdx, std::memory_order_release);
}

void EvolutionPolyAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    for (int i = 0; i < kMaxVoices; ++i)
        voices[static_cast<std::size_t>(i)].prepare(sampleRate, samplesPerBlock, i, &wavetables);
    partScratchBuffer.setSize(2, std::max(512, samplesPerBlock), false, true, true);
    masterGainSmooth.reset(sampleRate, 0.018);
    masterGainSmooth.setCurrentAndTargetValue(cp.masterGain ? cp.masterGain->load(std::memory_order_relaxed) : 0.5f);
    outgoingMidi.ensureSize(2048);
    outgoingMidi.clear();
}

void EvolutionPolyAudioProcessor::releaseResources()
{
    allNotesOff();
}

bool EvolutionPolyAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void EvolutionPolyAudioProcessor::snapshotVoiceParams(dsp::EvolverVoiceParams& out, double bpm) const noexcept
{
    auto ld = [](std::atomic<float>* ptr) noexcept -> float {
        return ptr ? ptr->load(std::memory_order_relaxed) : 0.0f;
    };

    out.masterGain = ld(cp.masterGain);
    out.glideTime  = ld(cp.glideTime);
    out.analogSlop = ld(cp.analogSlop);
    out.bpm        = bpm;
    out.modWheel   = modWheelAtomic.load(std::memory_order_relaxed);
    out.aftertouch = aftertouchAtomic.load(std::memory_order_relaxed);
    out.pitchBendSemitones = pitchBendSemis;

    for (std::size_t i = 0; i < 2; ++i) {
        out.oscWave[i]  = static_cast<dsp::AnalogWave>(std::clamp(static_cast<int>(ld(cp.oscWave[i])), 0, 3));
        out.oscSemi[i]  = ld(cp.oscSemi[i]);
        out.oscFine[i]  = ld(cp.oscFine[i]);
        out.oscPW[i]    = ld(cp.oscPW[i]);
        out.oscLevel[i] = ld(cp.oscLevel[i]);

        out.digTable[i] = std::clamp(static_cast<int>(ld(cp.digTable[i])), 0, static_cast<int>(dsp::ProphetVSWavetables::kNumTables) - 1);
        out.digSemi[i]  = ld(cp.digSemi[i]);
        out.digFine[i]  = ld(cp.digFine[i]);
        out.digFM[i]    = ld(cp.digFM[i]);
        out.digRing[i]  = ld(cp.digRing[i]);
        out.digLevel[i] = ld(cp.digLevel[i]);
    }

    out.fltCutoff   = ld(cp.fltCutoff);
    out.fltSplit    = ld(cp.fltSplit);
    out.fltRes      = ld(cp.fltRes);
    out.flt4Pole    = ld(cp.flt4Pole) > 0.5f;
    out.fltEnvAmt   = ld(cp.fltEnvAmt);
    out.fltKeytrack = ld(cp.fltKeytrack);
    out.hpfCutoff   = ld(cp.hpfCutoff);

    out.fbFreq    = ld(cp.fbFreq);
    out.fbAmt     = ld(cp.fbAmt);
    out.fbDrive   = ld(cp.fbDrive);
    out.fbDamping = ld(cp.fbDamping);

    for (std::size_t e = 0; e < 3; ++e) {
        out.env[e].a = ld(cp.env[e][0]);
        out.env[e].d = ld(cp.env[e][1]);
        out.env[e].s = ld(cp.env[e][2]);
        out.env[e].r = ld(cp.env[e][3]);
    }

    const int maxShape = 4;
    const int maxDest  = static_cast<int>(dsp::ModDest::kCount) - 1;
    const int maxSrc   = static_cast<int>(dsp::ModSource::kCount) - 1;

    for (std::size_t l = 0; l < 4; ++l) {
        out.lfo[l].rateHz    = ld(cp.lfo[l].rate);
        out.lfo[l].shape     = static_cast<dsp::LfoShape>(std::clamp(static_cast<int>(ld(cp.lfo[l].shape)), 0, maxShape));
        out.lfo[l].tempoSync = ld(cp.lfo[l].sync) > 0.5f;
        out.lfo[l].syncDiv   = ld(cp.lfo[l].div);
        out.lfo[l].keySync   = ld(cp.lfo[l].keySync) > 0.5f;
        out.lfo[l].amount    = ld(cp.lfo[l].amt);
        out.lfo[l].dest      = static_cast<dsp::ModDest>(std::clamp(static_cast<int>(ld(cp.lfo[l].dest)), 0, maxDest));
    }

    for (std::size_t t = 0; t < 3; ++t) {
        out.delay.tapTimeSec[t] = ld(cp.dlyTime[t]);
        out.delay.tapLevel[t]   = ld(cp.dlyLvl[t]);
    }
    out.delay.feedback  = ld(cp.dlyFb);
    out.delay.dampingHz = ld(cp.dlyDamp);
    out.delay.pingPong  = ld(cp.dlyPingPong) > 0.5f;
    out.delay.hardInput = ld(cp.dlyHardPP) > 0.5f;

    out.dirtDecimate = ld(cp.dirtDecimate);
    out.dirtHack     = ld(cp.dirtHack);
    out.dirtDrive    = ld(cp.dirtDrive);

    out.seqBpmDiv = static_cast<double>(std::max(1.0f, ld(cp.seqBpmDiv)));
    for (std::size_t lane = 0; lane < 4; ++lane) {
        auto& dst = out.seqLanes[lane];
        const auto& src = cp.seqLanes[lane];
        dst.dest   = static_cast<dsp::SeqDest>(std::clamp(static_cast<int>(ld(src.dest)), 0, 14));
        dst.length = std::clamp(static_cast<int>(ld(src.len)), 1, 16);
        dst.depth  = ld(src.depth);
        dst.slew   = ld(src.slew);
        for (std::size_t st = 0; st < 16; ++st) {
            dst.steps[st] = ld(src.steps[st]);
            dst.rests[st] = ld(src.rests[st]) > 0.5f;
        }
    }

    for (std::size_t m = 0; m < 8; ++m) {
        out.modMatrix[m].source = static_cast<dsp::ModSource>(std::clamp(static_cast<int>(ld(cp.modMatrix[m].src)), 0, maxSrc));
        out.modMatrix[m].dest   = static_cast<dsp::ModDest>(std::clamp(static_cast<int>(ld(cp.modMatrix[m].dest)), 0, maxDest));
        out.modMatrix[m].amount = ld(cp.modMatrix[m].amt);
    }
}

void EvolutionPolyAudioProcessor::syncSplitLayerMatrix() noexcept
{
    auto ld = [](std::atomic<float>* ptr) noexcept -> float {
        return ptr ? ptr->load(std::memory_order_relaxed) : 0.0f;
    };
    for (std::size_t i = 0; i < static_cast<std::size_t>(kNumComboParts); ++i) {
        const auto& src = cp.parts[i];
        auto& dst = splitLayerMatrix.parts[i];
        dst.enabled        = ld(src.enabled) > 0.5f;
        dst.localControl   = ld(src.localCtrl) > 0.5f;
        dst.seqEnabled     = ld(src.seqEn) > 0.5f;
        dst.keyLow         = std::clamp(static_cast<int>(ld(src.keyLo)), 0, 127);
        dst.keyHigh        = std::clamp(static_cast<int>(ld(src.keyHi)), 0, 127);
        dst.velLow         = std::clamp(static_cast<int>(ld(src.velLo)), 1, 127);
        dst.velHigh        = std::clamp(static_cast<int>(ld(src.velHi)), 1, 127);
        dst.transpose      = std::clamp(static_cast<int>(ld(src.transpose)), -24, 24);
        dst.level          = std::clamp(ld(src.level), 0.0f, 1.0f);
        dst.pan            = std::clamp(ld(src.pan), -1.0f, 1.0f);
        dst.midiChannel    = std::clamp(static_cast<int>(ld(src.midiCh)), 0, 16);
        dst.midiOutChannel = std::clamp(static_cast<int>(ld(src.midiOutCh)), 0, 16);
    }
}

void EvolutionPolyAudioProcessor::applySplitMatrixToAPVTS(const sfal::dsp::SplitLayerMatrix& m)
{
    auto setP = [this](const juce::String& id, float plainVal) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(plainVal));
    };
    for (int i = 0; i < kNumComboParts; ++i) {
        const auto& pt = m.parts[static_cast<std::size_t>(i)];
        const juce::String p = "part" + juce::String(i + 1) + "_";
        setP(p + "enabled",   pt.enabled ? 1.0f : 0.0f);
        setP(p + "local",     pt.localControl ? 1.0f : 0.0f);
        setP(p + "seq_en",    pt.seqEnabled ? 1.0f : 0.0f);
        setP(p + "key_lo",    static_cast<float>(pt.keyLow));
        setP(p + "key_hi",    static_cast<float>(pt.keyHigh));
        setP(p + "vel_lo",    static_cast<float>(pt.velLow));
        setP(p + "vel_hi",    static_cast<float>(pt.velHigh));
        setP(p + "transpose", static_cast<float>(pt.transpose));
        setP(p + "level",     pt.level);
        setP(p + "pan",       pt.pan);
        setP(p + "midi_ch",   static_cast<float>(pt.midiChannel));
        setP(p + "midi_out",  static_cast<float>(pt.midiOutChannel));
    }
}

void EvolutionPolyAudioProcessor::applySplitFullLayer()
{
    sfal::dsp::SplitLayerMatrix m;
    m.setFullLayer();
    applySplitMatrixToAPVTS(m);
}

void EvolutionPolyAudioProcessor::applySplitAtMiddleC()
{
    sfal::dsp::SplitLayerMatrix m;
    m.setSplitAtMiddleC();
    applySplitMatrixToAPVTS(m);
}

void EvolutionPolyAudioProcessor::applyFourZoneSplit()
{
    // Switch to 4-Part Split/Layer Combo mode automatically so key zones play 4 instruments immediately
    if (auto* p = apvts.getParameter("voice_mode"))
        p->setValueNotifyingHost(p->convertTo0to1(2.0f));

    sfal::dsp::SplitLayerMatrix m;
    // Part A: C1-B1 (MIDI 36-47)  — Bass
    m.parts[0] = { true, true, 36, 47, 1, 127, 0, 0.92f, -0.15f, 0, 0, true };
    // Part B: C2-B2 (MIDI 48-59)  — Pluck / Keys
    m.parts[1] = { true, true, 48, 59, 1, 127, 0, 0.88f,  0.15f, 0, 0, true };
    // Part C: C3-B3 (MIDI 60-71)  — Pad / Choir
    m.parts[2] = { true, true, 60, 71, 1, 127, 0, 0.85f, -0.25f, 0, 0, true };
    // Part D: C4-C6 (MIDI 72-96)  — Lead / Bell
    m.parts[3] = { true, true, 72, 96, 1, 127, 0, 0.85f,  0.25f, 0, 0, true };
    applySplitMatrixToAPVTS(m);
}

int EvolutionPolyAudioProcessor::allocateVoiceInRange(int midiNote, int startIdx, int endIdx) noexcept
{
    const int lo = std::clamp(startIdx, 0, kMaxVoices - 1);
    const int hi = std::clamp(endIdx, lo + 1, kMaxVoices);

    // 1. Reuse voice already playing this note
    for (int i = lo; i < hi; ++i) {
        if (voices[static_cast<std::size_t>(i)].midiNote == midiNote &&
            voices[static_cast<std::size_t>(i)].isActive())
            return i;
    }
    // 2. First inactive voice
    for (int i = lo; i < hi; ++i) {
        if (!voices[static_cast<std::size_t>(i)].isActive())
            return i;
    }
    // 3. Oldest voice stealing
    int oldestIdx = lo;
    uint64_t oldestAge = voices[static_cast<std::size_t>(lo)].age;
    for (int i = lo + 1; i < hi; ++i) {
        if (voices[static_cast<std::size_t>(i)].age < oldestAge) {
            oldestAge = voices[static_cast<std::size_t>(i)].age;
            oldestIdx = i;
        }
    }
    return oldestIdx;
}

void EvolutionPolyAudioProcessor::handleNoteOn(int note, float velocity, const dsp::EvolverVoiceParams& p, int maxPoly) noexcept
{
    const int idx = allocateVoiceInRange(note, 0, maxPoly);
    auto& v = voices[static_cast<std::size_t>(idx)];
    const bool isSteal = v.isActive() && (v.midiNote != note);
    voiceRawNote[static_cast<std::size_t>(idx)] = note;
    voiceChannel[static_cast<std::size_t>(idx)] = 0;
    v.noteOn(note, velocity, ++noteAgeCounter, p, isSteal);
}

void EvolutionPolyAudioProcessor::handleNoteOff(int note) noexcept
{
    for (auto& v : voices) {
        if (v.isHeld && v.midiNote == note)
            v.noteOff();
    }
}

void EvolutionPolyAudioProcessor::allNotesOff() noexcept
{
    for (auto& v : voices) v.noteOff();
}

void EvolutionPolyAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    // Merge on-screen 88-key keyboard events into the block MIDI buffer (and light up pressed keys)
    keyboardState.processNextMidiBuffer(midiMessages, 0, numSamples, true);

    // Host BPM sync (fallback to 120 BPM)
    double bpm = 120.0;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (auto hostBpm = pos->getBpm())
                bpm = std::clamp(*hostBpm, 30.0, 300.0);
        }
    }
    lastBpm.store(bpm, std::memory_order_relaxed);

    const int mode = cp.voiceMode ? static_cast<int>(cp.voiceMode->load(std::memory_order_relaxed)) : 0;
    const bool isCombo = (mode == 2);
    const bool multiCh = cp.comboMultiCh && (cp.comboMultiCh->load(std::memory_order_relaxed) > 0.5f);
    const int activePart = std::clamp(activeComboPart.load(std::memory_order_relaxed), 0, kNumComboParts - 1);
    const int maxPoly = (mode == 1) ? 16 : 8;

    syncSplitLayerMatrix();

    dsp::EvolverVoiceParams vp;
    snapshotVoiceParams(vp, bpm);
    const float rawMasterGain = vp.masterGain;
    masterGainSmooth.setTargetValue(rawMasterGain);
    vp.masterGain = 1.0f; // smoothed master gain applied once on the summed stereo bus

    // Lock-free double-buffered read snapshot for 4-Part Combo Mode
    const int bufIdx = comboReadBufferIdx.load(std::memory_order_acquire);
    auto& activeComboParams = comboVoiceParamsBuffers[static_cast<std::size_t>(bufIdx)];

    if (isCombo) {
        activeComboParams[static_cast<std::size_t>(activePart)] = vp;
        const float mw = modWheelAtomic.load(std::memory_order_relaxed);
        const float at = aftertouchAtomic.load(std::memory_order_relaxed);
        for (int i = 0; i < kNumComboParts; ++i) {
            auto& cvp = activeComboParams[static_cast<std::size_t>(i)];
            const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(i)];
            float gL = 1.0f, gR = 1.0f;
            zone.getPanGains(gL, gR);
            cvp.bpm = bpm;
            cvp.masterGain = 0.55f; // headroom scaling; global masterGain applied on summed bus
            cvp.partGainL = gL;
            cvp.partGainR = gR;
            cvp.seqEnabled = zone.seqEnabled;
            cvp.modWheel = mw;
            cvp.aftertouch = at;
            cvp.pitchBendSemitones = pitchBendSemis;
        }
    }

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);

    // Sample-accurate MIDI event splitting (+ zero-allocation per-part MIDI Out)
    outgoingMidi.clear();
    int currentSample = 0;
    for (const auto meta : midiMessages) {
        const int eventPos = std::clamp(meta.samplePosition, currentSample, numSamples);
        const int chunkLen = eventPos - currentSample;

        if (chunkLen > 0) {
            if (isCombo) {
                for (int i = 0; i < kMaxVoices; ++i) {
                    auto& v = voices[static_cast<std::size_t>(i)];
                    if (v.isActive()) {
                        const int partIdx = i / 4; // 4x4 sub-pool: A=0..3, B=4..7, C=8..11, D=12..15
                        v.render(outL + currentSample, outR + currentSample, chunkLen,
                                 activeComboParams[static_cast<std::size_t>(partIdx)]);
                    }
                }
            } else {
                for (int i = 0; i < kMaxVoices; ++i) {
                    auto& v = voices[static_cast<std::size_t>(i)];
                    if (v.isActive())
                        v.render(outL + currentSample, outR + currentSample, chunkLen, vp);
                }
            }
            currentSample = eventPos;
        }

        const auto msg = meta.getMessage();
        if (msg.isNoteOn()) {
            if (isCombo) {
                const int rawNote = msg.getNoteNumber();
                const int vel127  = static_cast<int>(msg.getVelocity());
                const int ch      = msg.getChannel();
                for (int pt = 0; pt < kNumComboParts; ++pt) {
                    const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(pt)];
                    if (multiCh && ch != (pt + 1)) continue;
                    if (!zone.matchesNote(rawNote, vel127, ch)) continue;

                    const int playedNote = zone.applyTranspose(rawNote);
                    if (zone.localControl) {
                        const int startV = pt * 4;
                        const int vIdx = allocateVoiceInRange(rawNote, startV, startV + 4);
                        auto& v = voices[static_cast<std::size_t>(vIdx)];
                        const bool isSteal = v.isActive() && (v.midiNote != playedNote);
                        voiceRawNote[static_cast<std::size_t>(vIdx)] = rawNote;
                        voiceChannel[static_cast<std::size_t>(vIdx)] = ch;
                        v.noteOn(playedNote, msg.getFloatVelocity(), ++noteAgeCounter,
                                 activeComboParams[static_cast<std::size_t>(pt)], isSteal);
                    }
                    if (zone.midiOutChannel >= 1 && zone.midiOutChannel <= 16) {
                        outgoingMidi.addEvent(
                            juce::MidiMessage::noteOn(zone.midiOutChannel, playedNote, msg.getVelocity()),
                            eventPos);
                    }
                }
            } else {
                handleNoteOn(msg.getNoteNumber(), msg.getFloatVelocity(), vp, maxPoly);
            }
        } else if (msg.isNoteOff()) {
            if (isCombo) {
                const int rawNote = msg.getNoteNumber();
                const int ch      = msg.getChannel();
                for (int pt = 0; pt < kNumComboParts; ++pt) {
                    const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(pt)];
                    if (multiCh && ch != (pt + 1)) continue;
                    if (!zone.matchesChannel(ch)) continue;

                    if (zone.localControl) {
                        const int startV = pt * 4;
                        for (int i = startV; i < startV + 4; ++i) {
                            auto& v = voices[static_cast<std::size_t>(i)];
                            if (!v.isHeld) continue;
                            if (voiceRawNote[static_cast<std::size_t>(i)] != rawNote) continue;
                            if (multiCh && voiceChannel[static_cast<std::size_t>(i)] != ch) continue;
                            v.noteOff();
                        }
                    }
                    if (zone.midiOutChannel >= 1 && zone.midiOutChannel <= 16) {
                        outgoingMidi.addEvent(
                            juce::MidiMessage::noteOff(zone.midiOutChannel, zone.applyTranspose(rawNote), msg.getVelocity()),
                            eventPos);
                    }
                }
            } else {
                handleNoteOff(msg.getNoteNumber());
            }
        } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            allNotesOff();
        } else if (msg.isController()) {
            if (msg.getControllerNumber() == 1) {
                const float mw = static_cast<float>(msg.getControllerValue()) / 127.0f;
                modWheelAtomic.store(mw, std::memory_order_relaxed);
                vp.modWheel = mw;
                for (auto& cvp : activeComboParams) cvp.modWheel = mw;
            }
            if (isCombo) {
                const int ch = msg.getChannel();
                for (int pt = 0; pt < kNumComboParts; ++pt) {
                    const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(pt)];
                    if (zone.matchesChannel(ch) && zone.midiOutChannel >= 1 && zone.midiOutChannel <= 16) {
                        auto remapped = msg;
                        remapped.setChannel(zone.midiOutChannel);
                        outgoingMidi.addEvent(remapped, eventPos);
                    }
                }
            }
        } else if (msg.isChannelPressure()) {
            const float at = static_cast<float>(msg.getChannelPressureValue()) / 127.0f;
            aftertouchAtomic.store(at, std::memory_order_relaxed);
            vp.aftertouch = at;
            for (auto& cvp : activeComboParams) cvp.aftertouch = at;
            if (isCombo) {
                const int ch = msg.getChannel();
                for (int pt = 0; pt < kNumComboParts; ++pt) {
                    const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(pt)];
                    if (zone.matchesChannel(ch) && zone.midiOutChannel >= 1 && zone.midiOutChannel <= 16) {
                        auto remapped = msg;
                        remapped.setChannel(zone.midiOutChannel);
                        outgoingMidi.addEvent(remapped, eventPos);
                    }
                }
            }
        } else if (msg.isPitchWheel()) {
            const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            pitchBendSemis = norm * 2.0f;
            vp.pitchBendSemitones = pitchBendSemis;
            for (auto& cvp : activeComboParams) cvp.pitchBendSemitones = pitchBendSemis;
            if (isCombo) {
                const int ch = msg.getChannel();
                for (int pt = 0; pt < kNumComboParts; ++pt) {
                    const auto& zone = splitLayerMatrix.parts[static_cast<std::size_t>(pt)];
                    if (zone.matchesChannel(ch) && zone.midiOutChannel >= 1 && zone.midiOutChannel <= 16) {
                        auto remapped = msg;
                        remapped.setChannel(zone.midiOutChannel);
                        outgoingMidi.addEvent(remapped, eventPos);
                    }
                }
            }
        }
    }

    // Render remaining samples after the last MIDI event
    const int remaining = numSamples - currentSample;
    if (remaining > 0) {
        if (isCombo) {
            for (int i = 0; i < kMaxVoices; ++i) {
                auto& v = voices[static_cast<std::size_t>(i)];
                if (v.isActive()) {
                    const int partIdx = i / 4;
                    v.render(outL + currentSample, outR + currentSample, remaining,
                             activeComboParams[static_cast<std::size_t>(partIdx)]);
                }
            }
        } else {
            for (int i = 0; i < kMaxVoices; ++i) {
                auto& v = voices[static_cast<std::size_t>(i)];
                if (v.isActive())
                    v.render(outL + currentSample, outR + currentSample, remaining, vp);
            }
        }
    }

    int activeCount = 0;
    for (int i = 0; i < kMaxVoices; ++i) {
        if (voices[static_cast<std::size_t>(i)].isActive())
            ++activeCount;
    }
    activeVoicesDisplay.store(activeCount, std::memory_order_relaxed);

    // Smoothed master gain + gentle soft-limit bus + NaN/Inf guard + stereo output metering
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int s = 0; s < numSamples; ++s) {
        const float mg = masterGainSmooth.getNextValue();
        const float l = dsp::sanitizeAudio(dsp::fastTanh(outL[s] * mg));
        const float r = dsp::sanitizeAudio(dsp::fastTanh(outR[s] * mg));
        outL[s] = l;
        outR[s] = r;
        peakL = std::max(peakL, std::fabs(l));
        peakR = std::max(peakR, std::fabs(r));
    }

    meterL.store(peakL, std::memory_order_relaxed);
    meterR.store(peakR, std::memory_order_relaxed);

    // Gentle demo gate when 7-day trial expires: mute 2s every 20s
    if (!licenseManager.isAuthorized()) {
        const int period = std::max(1, static_cast<int>(getSampleRate() * 20.0));
        const int muteLen = static_cast<int>(getSampleRate() * 2.0);
        demoSampleCounter = (demoSampleCounter + numSamples) % period;
        if (demoSampleCounter < muteLen)
            buffer.clear();
    }

    scopeFifo.pushBlock(outL, outR, numSamples);

    midiMessages.swapWith(outgoingMidi);
    outgoingMidi.clear();
}

void EvolutionPolyAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

const juce::String EvolutionPolyAudioProcessor::getProgramName(int index)
{
    const int i = std::clamp(index, 0, static_cast<int>(sfal::presets::kFactoryPresets50.size()) - 1);
    const auto name = sfal::presets::kFactoryPresets50[static_cast<std::size_t>(i)].name;
    return juce::String::fromUTF8(name.data(), static_cast<int>(name.size()));
}

void EvolutionPolyAudioProcessor::applyPreset(int index)
{
    currentPresetIndex = std::clamp(index, 0, static_cast<int>(sfal::presets::kFactoryPresets50.size()) - 1);
    sfal::presets::loadFactoryPreset(apvts, currentPresetIndex, aliveFlag);
}

juce::File EvolutionPolyAudioProcessor::getUserPresetsDirectory()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("Signal Forge Audio Labs")
                   .getChildFile("EvoForge")
                   .getChildFile("Presets");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

bool EvolutionPolyAudioProcessor::saveUserPreset(const juce::File& targetFile)
{
    auto file = targetFile.hasFileExtension(".sfapreset")
                    ? targetFile
                    : targetFile.withFileExtension(".sfapreset");

    const int activePart = std::clamp(activeComboPart.load(std::memory_order_relaxed), 0, kNumComboParts - 1);
    comboPartStates[static_cast<std::size_t>(activePart)] = apvts.copyState();

    auto root = juce::ValueTree("EVOLUTION_POLY_STATE");
    root.setProperty("activeComboPart", activePart, nullptr);
    root.appendChild(apvts.copyState(), nullptr);

    auto comboNode = juce::ValueTree("COMBO_PARTS");
    for (int i = 0; i < kNumComboParts; ++i) {
        auto part = juce::ValueTree("PART_" + juce::String(i));
        if (comboPartStates[static_cast<std::size_t>(i)].isValid())
            part.appendChild(comboPartStates[static_cast<std::size_t>(i)].createCopy(), nullptr);
        comboNode.appendChild(part, nullptr);
    }
    root.appendChild(comboNode, nullptr);

    auto xml = root.createXml();
    if (xml == nullptr)
        return false;

    xml->setAttribute("sfalProduct", "EvoForge");
    xml->setAttribute("presetVersion", 1);
    return xml->writeTo(file);
}

bool EvolutionPolyAudioProcessor::loadUserPreset(const juce::File& sourceFile)
{
    if (!sourceFile.existsAsFile())
        return false;

    // Reject oversized preset XML files (> 1 MB) before parsing
    constexpr juce::int64 kMaxPresetBytes = 1024 * 1024;
    const auto fileSize = sourceFile.getSize();
    if (fileSize <= 0 || fileSize > kMaxPresetBytes)
        return false;

    auto xml = juce::XmlDocument::parse(sourceFile);
    if (xml == nullptr)
        return false;

    const auto root = juce::ValueTree::fromXml(*xml);
    if (root.hasType("EVOLUTION_POLY_STATE")) {
        const int activePart = std::clamp(static_cast<int>(root.getProperty("activeComboPart", 0)), 0, kNumComboParts - 1);
        activeComboPart.store(activePart, std::memory_order_relaxed);

        if (auto params = root.getChildWithName(apvts.state.getType()); params.isValid())
            apvts.replaceState(params.createCopy());

        if (auto comboNode = root.getChildWithName("COMBO_PARTS"); comboNode.isValid()) {
            for (int i = 0; i < kNumComboParts; ++i) {
                if (auto part = comboNode.getChildWithName("PART_" + juce::String(i)); part.isValid() && part.getNumChildren() > 0)
                    comboPartStates[static_cast<std::size_t>(i)] = part.getChild(0).createCopy();
            }
        }
        return true;
    }

    if (root.hasType(apvts.state.getType())) {
        apvts.replaceState(root);
        return true;
    }

    return false;
}

void EvolutionPolyAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Save active part snapshot before serializing
    const int activePart = std::clamp(activeComboPart.load(std::memory_order_relaxed), 0, kNumComboParts - 1);
    comboPartStates[static_cast<std::size_t>(activePart)] = apvts.copyState();

    auto root = juce::ValueTree("EVOLUTION_POLY_STATE");
    root.setProperty("activeComboPart", activePart, nullptr);
    root.appendChild(apvts.copyState(), nullptr);

    auto comboNode = juce::ValueTree("COMBO_PARTS");
    for (int i = 0; i < kNumComboParts; ++i) {
        auto part = juce::ValueTree("PART_" + juce::String(i));
        if (comboPartStates[static_cast<std::size_t>(i)].isValid())
            part.appendChild(comboPartStates[static_cast<std::size_t>(i)].createCopy(), nullptr);
        comboNode.appendChild(part, nullptr);
    }
    root.appendChild(comboNode, nullptr);

    if (std::unique_ptr<juce::XmlElement> xml = root.createXml())
        copyXmlToBinary(*xml, destData);
}

void EvolutionPolyAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (!xmlState) return;

    const auto root = juce::ValueTree::fromXml(*xmlState);
    if (root.hasType("EVOLUTION_POLY_STATE")) {
        const int activePart = std::clamp(static_cast<int>(root.getProperty("activeComboPart", 0)), 0, kNumComboParts - 1);
        activeComboPart.store(activePart, std::memory_order_relaxed);

        if (auto params = root.getChildWithName(apvts.state.getType()); params.isValid())
            apvts.replaceState(params.createCopy());

        if (auto comboNode = root.getChildWithName("COMBO_PARTS"); comboNode.isValid()) {
            for (int i = 0; i < kNumComboParts; ++i) {
                if (auto part = comboNode.getChildWithName("PART_" + juce::String(i)); part.isValid() && part.getNumChildren() > 0)
                    comboPartStates[static_cast<std::size_t>(i)] = part.getChild(0).createCopy();
            }
        }
    } else if (root.hasType(apvts.state.getType())) {
        // Backwards compatibility with older single-tree states
        apvts.replaceState(root);
    }
}

juce::AudioProcessorEditor* EvolutionPolyAudioProcessor::createEditor()
{
    return new EvolutionPolyAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EvolutionPolyAudioProcessor();
}
