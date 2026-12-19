#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include "dsp/EvolverVoice.h"
#include "dsp/SplitLayer.h"
#include "licensing/SfalLicenseManager.h"
#include "ui/StereoScope.h"

class EvolutionPolyAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kMaxVoices = 16;
    static constexpr int kNumComboParts = 4;
    static constexpr int kNumPresets = 62;

    EvolutionPolyAudioProcessor();
    ~EvolutionPolyAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return kNumPresets; }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Thread-safe meter readings for editor
    float getMeterL() const noexcept { return meterL.load(std::memory_order_relaxed); }
    float getMeterR() const noexcept { return meterR.load(std::memory_order_relaxed); }
    sfal::ui::LockFreeStereoScopeFifo& getScopeFifo() noexcept { return scopeFifo; }
    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }
    double getCurrentBpm() const noexcept { return lastBpm.load(std::memory_order_relaxed); }
    int getActiveVoiceCount() const noexcept { return activeVoicesDisplay.load(std::memory_order_relaxed); }

    // 4-Voice Combo Mode (Parts A..D)
    void selectComboPart(int partIndex);
    int  getActiveComboPart() const noexcept { return activeComboPart.load(std::memory_order_relaxed); }
    int  getVoiceMode() const noexcept {
        return cp.voiceMode ? static_cast<int>(cp.voiceMode->load(std::memory_order_relaxed)) : 0;
    }

    // 4-Part Split & Layer performance preset helpers (updates APVTS on message thread)
    void applySplitFullLayer();
    void applySplitAtMiddleC();
    void applyFourZoneSplit();
    void setComboPartPreset(int partIndex, int presetIndex);
    int  getComboPartPreset(int partIndex) const noexcept {
        const int i = std::clamp(partIndex, 0, kNumComboParts - 1);
        return comboPartPresetIndex[static_cast<std::size_t>(i)];
    }

    void applyPreset(int index);

    // Offline Ed25519 license & 7-day trial manager
    sfal::licensing::SfalLicenseManager& getLicenseManager() noexcept { return licenseManager; }

    // User preset (.sfapreset) XML file I/O (includes all 4 Combo parts)
    static juce::File getUserPresetsDirectory();
    bool saveUserPreset(const juce::File& targetFile);
    bool loadUserPreset(const juce::File& sourceFile);

private:
    struct CachedParams {
        std::atomic<float>* voiceMode        = nullptr;
        std::atomic<float>* comboMultiCh     = nullptr;
        std::atomic<float>* masterGain       = nullptr;
        std::atomic<float>* glideTime        = nullptr;
        std::atomic<float>* analogSlop       = nullptr;

        std::array<std::atomic<float>*, 2> oscWave{}, oscSemi{}, oscFine{}, oscPW{}, oscLevel{};
        std::array<std::atomic<float>*, 2> digTable{}, digSemi{}, digFine{}, digFM{}, digRing{}, digLevel{};

        std::atomic<float>* fltCutoff   = nullptr;
        std::atomic<float>* fltSplit    = nullptr;
        std::atomic<float>* fltRes      = nullptr;
        std::atomic<float>* flt4Pole    = nullptr;
        std::atomic<float>* fltEnvAmt   = nullptr;
        std::atomic<float>* fltKeytrack = nullptr;
        std::atomic<float>* hpfCutoff   = nullptr;

        std::atomic<float>* fbFreq      = nullptr;
        std::atomic<float>* fbAmt       = nullptr;
        std::atomic<float>* fbDrive     = nullptr;
        std::atomic<float>* fbDamping   = nullptr;

        std::array<std::array<std::atomic<float>*, 4>, 3> env{}; // [envIdx][A,D,S,R]
        struct LfoPtrs {
            std::atomic<float>* rate    = nullptr;
            std::atomic<float>* shape   = nullptr;
            std::atomic<float>* sync    = nullptr;
            std::atomic<float>* div     = nullptr;
            std::atomic<float>* keySync = nullptr;
            std::atomic<float>* amt     = nullptr;
            std::atomic<float>* dest    = nullptr;
        };
        std::array<LfoPtrs, 4> lfo{};

        std::array<std::atomic<float>*, 3> dlyTime{}, dlyLvl{};
        std::atomic<float>* dlyFb       = nullptr;
        std::atomic<float>* dlyDamp     = nullptr;
        std::atomic<float>* dlyPingPong = nullptr;
        std::atomic<float>* dlyHardPP   = nullptr;

        std::atomic<float>* dirtDecimate = nullptr;
        std::atomic<float>* dirtHack     = nullptr;
        std::atomic<float>* dirtDrive    = nullptr;

        std::atomic<float>* seqBpmDiv = nullptr;
        struct LanePtrs {
            std::atomic<float>* dest  = nullptr;
            std::atomic<float>* len   = nullptr;
            std::atomic<float>* depth = nullptr;
            std::atomic<float>* slew  = nullptr;
            std::array<std::atomic<float>*, 16> steps{};
            std::array<std::atomic<float>*, 16> rests{};
        };
        std::array<LanePtrs, 4> seqLanes{};

        struct ModSlotPtrs {
            std::atomic<float>* src  = nullptr;
            std::atomic<float>* dest = nullptr;
            std::atomic<float>* amt  = nullptr;
        };
        std::array<ModSlotPtrs, 8> modMatrix{};

        struct PartPtrs {
            std::atomic<float>* enabled   = nullptr;
            std::atomic<float>* localCtrl = nullptr;
            std::atomic<float>* seqEn     = nullptr;
            std::atomic<float>* keyLo     = nullptr;
            std::atomic<float>* keyHi     = nullptr;
            std::atomic<float>* velLo     = nullptr;
            std::atomic<float>* velHi     = nullptr;
            std::atomic<float>* transpose = nullptr;
            std::atomic<float>* level     = nullptr;
            std::atomic<float>* pan       = nullptr;
            std::atomic<float>* midiCh    = nullptr;
            std::atomic<float>* midiOutCh = nullptr;
        };
        std::array<PartPtrs, kNumComboParts> parts{};
    };

    void cacheParameterPointers();
    void initializeComboParts();
    void syncSplitLayerMatrix() noexcept;
    void applySplitMatrixToAPVTS(const sfal::dsp::SplitLayerMatrix& m);
    void snapshotVoiceParams(dsp::EvolverVoiceParams& out, double bpm) const noexcept;
    void snapshotVoiceParamsFromTree(const juce::ValueTree& state, dsp::EvolverVoiceParams& out, double bpm) const;
    int  allocateVoiceInRange(int midiNote, int startIdx, int endIdx) noexcept;
    void handleNoteOn(int note, float velocity, const dsp::EvolverVoiceParams& p, int maxPoly) noexcept;
    void handleNoteOff(int note) noexcept;
    void allNotesOff() noexcept;

    CachedParams cp;
    dsp::ProphetVSWavetables wavetables;
    std::array<dsp::EvolverVoice, kMaxVoices> voices;
    std::array<int, kMaxVoices> voiceRawNote{};
    std::array<int, kMaxVoices> voiceChannel{};
    uint64_t noteAgeCounter = 0;

    // 4-Part Split & Layer Performance Matrix
    sfal::dsp::SplitLayerMatrix splitLayerMatrix;
    juce::MidiBuffer outgoingMidi;

    // 4-Voice Combo Mode state (lock-free double-buffered voice param snapshots)
    std::array<juce::ValueTree, kNumComboParts>                         comboPartStates;
    std::array<std::array<dsp::EvolverVoiceParams, kNumComboParts>, 2>  comboVoiceParamsBuffers;
    std::atomic<int> comboReadBufferIdx { 0 };
    std::array<int, kNumComboParts>                                     comboPartPresetIndex { 18, 34, 0, 26 };
    std::atomic<int> activeComboPart { 0 };

    // Pre-allocated scratch buffer & master gain smoother
    juce::AudioBuffer<float> partScratchBuffer;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGainSmooth;

    // Lock-free MIDI expression atomics
    std::atomic<float> modWheelAtomic { 0.0f };
    std::atomic<float> aftertouchAtomic { 0.0f };
    float pitchBendSemis = 0.0f;

    int currentPresetIndex = 0;
    std::atomic<float>  meterL { 0.0f };
    std::atomic<float>  meterR { 0.0f };
    sfal::ui::LockFreeStereoScopeFifo scopeFifo;
    juce::MidiKeyboardState keyboardState;
    sfal::licensing::SfalLicenseManager licenseManager;
    int demoSampleCounter = 0;
    std::atomic<double> lastBpm { 120.0 };
    std::atomic<int>    activeVoicesDisplay { 0 };
    std::shared_ptr<std::atomic<bool>> aliveFlag = std::make_shared<std::atomic<bool>>(true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EvolutionPolyAudioProcessor)
};
