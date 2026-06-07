#include "MorphEngine.h"

float MorphEngine::readSample(const juce::AudioBuffer<float>& buf, float pos, int ch) const
{
    if (buf.getNumSamples() == 0) return 0.0f;
    int ch_ = juce::jmin(ch, buf.getNumChannels() - 1);
    float idx = pos * (float)(buf.getNumSamples() - 1);
    int i0 = (int)idx;
    int i1 = juce::jmin(i0 + 1, buf.getNumSamples() - 1);
    float frac = idx - (float)i0;
    const float* data = buf.getReadPointer(ch_);
    return data[i0] + frac * (data[i1] - data[i0]);
}

float MorphEngine::blend(const juce::AudioBuffer<float>& bufA, float posA,
                          const juce::AudioBuffer<float>& bufB, float posB,
                          float morphAmount, int channel) const
{
    float sA = readSample(bufA, posA, channel);
    float sB = readSample(bufB, posB, channel);
    return (1.0f - morphAmount) * sA + morphAmount * sB;
}
