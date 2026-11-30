#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/PolishText.h"
#include "Core/SynthPresets.h"
#include "Core/Chords.h"

/** Blokowisko Synth: syntezator post-punkowy z generatorem akordow i basu. */
class SynthProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SynthProcessor();
    ~SynthProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blokowisko Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return (int) bsynth::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    int currentPreset = 0;

    bchords::Settings chordSettings() const;
    juce::File writeMidiToTemp (int what) const;
    bool writeMidi (const juce::File& f, int what) const;
    int exportLibrary (const juce::File& folder) const;
    juce::StringArray currentChordNames() const;
    int getCurrentChord() const { return curChord.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void pullParams();
    float get (const char* id) const { return prm.at (id)->load(); }

    struct SeqEv { int start, len, note; float vel; };
    struct SeqData { std::vector<SeqEv> ev; int len = 384; int stepsPerChord = 16; };
    std::vector<std::unique_ptr<SeqData>> seqPool;
    std::atomic<SeqData*> seq { nullptr };
    juce::String lastSeqKey;

    struct PendingOff { double endTick; int note; };
    std::array<PendingOff, 256> offs {};
    int numOffs = 0;
    double lastTick = -1;
    bool wasPlaying = false, wasRunning = false;
    double sr = 44100, internalPpq = 0;
    std::atomic<int> curChord { -1 };

    bsynth::Engine engine;
    std::map<juce::String, std::atomic<float>*> prm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthProcessor)
};
