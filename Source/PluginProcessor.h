#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DubChordGenerator.h"
#include "DubSynthEngine.h"

class DreamDubChordsProcessor : public juce::AudioProcessor {
public:
    DreamDubChordsProcessor();
    ~DreamDubChordsProcessor() override { engineActive.store(false, std::memory_order_release); }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { engineActive.store(false); synth.resetVoices(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool supportsMPE() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 20; }
    int getCurrentProgram() override { return currentPresetIdx; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void triggerGenerate();
    void triggerMutate();
    void triggerGenerateBar(int barIdx);
    juce::File exportMidiClipToFile();
    void loadFactoryPreset(int index);
    float getChannelPeak(int ch) const { return synth.chPeaks[size_t(std::clamp(ch, 0, 7))]; }
    int getActiveWtIndex() const { return synth.activeWtIndex.load(); }
    int getActiveWtIndex2() const { return synth.activeWtIndex2.load(); }
    float getActiveWtMorph() const { return synth.activeWtMorph.load(); }
    float getWavetablePoint(int wtIdx, float normX) const { return synth.getWavetablePoint(wtIdx, normX); }
    float getLfoPhase(int idx) const { return synth.lfoCurrentPhase[size_t(std::clamp(idx, 0, 2))]; }
    float getLfoVal(int idx) const { return synth.lfoCurrentVal[size_t(std::clamp(idx, 0, 2))]; }

    juce::AudioProcessorValueTreeState apvts;
    DubChordGenerator generator;
    std::atomic<int> currentStep { -1 };
    std::atomic<bool> engineActive { false };
    int currentPresetIdx = 0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    DubSynthEngine synth;

    double currentSampleRate = 44100.0;
    double stepPhase = 0.0;
    int internalStep = 0;
    int heldMidiNotes = 0;
    int activeRootNote = 36;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DreamDubChordsProcessor)
};
