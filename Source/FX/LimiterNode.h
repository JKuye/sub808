#pragma once
#include "FXNode.h"
#include <array>

class LimiterNode : public FXNode
{
public:
    LimiterNode() : FXNode("limiter") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    float gainReduction = 1.0f;
    float releaseCoeff  = 0.0f;
    float cachedRelease = -1.0f;
};
