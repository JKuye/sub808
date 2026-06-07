#pragma once
#include "FXNode.h"
#include <array>

class TransientNode : public FXNode
{
public:
    TransientNode() : FXNode("transient") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    // Dual envelope follower for attack/sustain detection
    std::array<float, 2> fastEnv { 0.f, 0.f };
    std::array<float, 2> slowEnv { 0.f, 0.f };
    float fastAttack=0, fastRelease=0;
    float slowAttack=0, slowRelease=0;
};
