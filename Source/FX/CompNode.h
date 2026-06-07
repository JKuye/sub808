#pragma once
#include "FXNode.h"
#include <array>

class CompNode : public FXNode
{
public:
    CompNode() : FXNode("comp") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    std::array<float, 2> envLevel { 0.f, 0.f };
    float attackCoeff = 0, releaseCoeff = 0;
    float cachedAttack = -1, cachedRelease = -1;
};
