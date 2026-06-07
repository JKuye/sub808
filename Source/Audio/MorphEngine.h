#pragma once
#include <JuceHeader.h>

// Cross-fades between two sample buffers at the same normalised read position
class MorphEngine
{
public:
    MorphEngine() = default;

    // Returns a linearly interpolated sample value blended between A and B
    float blend(const juce::AudioBuffer<float>& bufA, float posA,
                const juce::AudioBuffer<float>& bufB, float posB,
                float morphAmount, int channel) const;

private:
    float readSample(const juce::AudioBuffer<float>& buf, float pos, int ch) const;
};
