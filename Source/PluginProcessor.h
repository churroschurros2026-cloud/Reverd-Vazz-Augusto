#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/ReverbEngine.h"
#include "PresetManager.h"

class VazzProcessor : public juce::AudioProcessor {
public:
    VazzProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Reverb VAZZ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 28.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    std::atomic<float> inPeak{0}, outL{0}, outR{0};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    ReverbEngine engine;
    juce::AudioBuffer<float> scratch;
};
