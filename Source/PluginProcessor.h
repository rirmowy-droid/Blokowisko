#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Core/Engine.h"
#include "Core/MidiWriter.h"

#include "Common/PolishText.h"

/** Blokowisko: automat perkusyjny do post-punku i zimnej fali. */
class BlokProcessor : public juce::AudioProcessor
{
public:
    BlokProcessor();
    ~BlokProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Blokowisko"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- wzory (watek wiadomosci) ---
    void loadLibraryPattern (int index, bool alsoMachine);
    int  getLibraryIndex() const { return libraryIndex; }
    blok::Pattern& pattern() { return engine.pattern; }
    void setStep (int lane, int step, uint8_t v);
    void setLength (int len);
    void clearPattern();
    blok::Pattern currentPatternForExport() const;

    // --- MIDI ---
    juce::File writeMidiToTemp (int bars) const;
    bool writeMidi (const juce::File& f, int bars) const;
    int exportLibrary (const juce::File& folder) const;

    // --- sample ---
    juce::String loadSampleFolder (const juce::File& folder); // zwraca opis wyniku
    juce::String getSampleFolderName() const { return sampleFolder.getFileName(); }
    juce::StringArray sampleNames;

    static juce::StringArray studioNames();
    void applyStudio (int index);
    void audition (int lane) { engine.audition (lane, 0.9f); }
    int getPlayStep() const { return engine.playStep.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::String laneId (const char* what, int lane) { return juce::String (what) + juce::String (lane); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pullParams();

    blok::Engine engine;
    int libraryIndex = 0;
    double sr = 44100, internalPpq = 0;
    std::atomic<bool> hostPlaying { false };
    bool wasRunning = false;

    juce::File sampleFolder;
    std::vector<std::unique_ptr<blok::SampleData>> sampleStore; // nic nie jest zwalniane w trakcie pracy

    std::atomic<float>* pMachine = nullptr, *pSwing = nullptr, *pTempo = nullptr, *pRun = nullptr, *pSeq = nullptr;
    std::atomic<float>* pHan = nullptr, *pHanMs = nullptr, *pPlate = nullptr, *pTape = nullptr, *pCrush = nullptr, *pMaster = nullptr;
    std::atomic<float>* pGated = nullptr, *pGateMs = nullptr, *pHedges = nullptr, *pSqueeze = nullptr, *pParallel = nullptr;
    std::atomic<float>* pEra = nullptr, *pConsole = nullptr, *pConsDrive = nullptr, *pTapeType = nullptr;
    std::atomic<float>* pLvl[blok::kNumLanes] {}, *pTune[blok::kNumLanes] {}, *pDec[blok::kNumLanes] {}, *pPan[blok::kNumLanes] {}, *pMute[blok::kNumLanes] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlokProcessor)
};
