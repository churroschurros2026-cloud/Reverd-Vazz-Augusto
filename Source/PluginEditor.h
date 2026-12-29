#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Everything is laid out in the 1536x1024 space of the reference image and scaled.
class VazzCanvas : public juce::Component, private juce::Timer {
public:
    explicit VazzCanvas(VazzProcessor&);
    void paint(juce::Graphics&) override;
private:
    void timerCallback() override;
    float value(const char*) const;
    VazzProcessor& proc;
    juce::Image background;
    struct Knob : juce::Slider { void paint(juce::Graphics&) override; };
    std::array<Knob,8> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,8> links;
    std::array<juce::TextButton,16> hits;
    std::unique_ptr<juce::FileChooser> chooser;
    std::array<float,60> history{};
    float meter[3]{};
};

class VazzEditor : public juce::AudioProcessorEditor {
public:
    explicit VazzEditor(VazzProcessor&);
    void resized() override;
private:
    VazzCanvas canvas;
};
