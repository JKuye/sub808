#pragma once
#include "FXNode.h"

class TremoloNode : public FXNode
{
public:
    TremoloNode() : FXNode("tremolo") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;

    void setHostBPM(double bpm) { hostBPM = bpm; }

private:
    float phase = 0.0f;
    double hostBPM = 120.0;
};
