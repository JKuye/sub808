#pragma once
#include "FXNode.h"
#include <array>

class BitcrusherNode : public FXNode
{
public:
    BitcrusherNode() : FXNode("crusher") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    std::array<float, 2> sampleHold { 0.f, 0.f };
    std::array<float, 2> samplePhase { 0.f, 0.f };
};
