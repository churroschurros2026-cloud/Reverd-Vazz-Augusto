#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class PresetManager {
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState&);
    static int count();
    static juce::StringArray names();
    juce::String currentName() const;
    void load(int index);
    void step(int delta);
    void restore();
    void randomise();
    void save(const juce::File&);
    bool loadFile(const juce::File&);
    static juce::File folder();
private:
    void set(const char* id, float value);
    juce::AudioProcessorValueTreeState& state;
};
