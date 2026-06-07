#pragma once
#include "FXNode.h"

class RingModNode : public FXNode
{
public:
    RingModNode() : FXNode("ringmod") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    float phase = 0.0f;
};
