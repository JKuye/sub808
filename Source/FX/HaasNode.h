#pragma once
#include "FXNode.h"
#include <vector>
#include <array>

class HaasNode : public FXNode
{
public:
    HaasNode() : FXNode("haas") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    std::array<std::vector<float>, 2> delayLine;
    int writePos = 0;
    int maxDelaySamples = 0;

    // Sub LPF
    std::array<float, 2> subZ { 0.f, 0.f };
};
