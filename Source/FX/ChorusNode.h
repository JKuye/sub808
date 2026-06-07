#pragma once
#include "FXNode.h"
#include <array>
#include <vector>

class ChorusNode : public FXNode
{
public:
    ChorusNode() : FXNode("chorus") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;

private:
    static constexpr int kMaxDelayMs = 30;

    std::array<std::vector<float>, 2> delayLine;
    int writePos = 0;
    int delayLineSamples = 0;

    // Sub LPF for keeping sub mono
    struct OnePole { float z=0; float process(float x, float c){ z+=c*(x-z); return z; } };
    std::array<OnePole, 2> subLpf;

    float lfoPhaseL = 0.0f;
    float lfoPhaseR = 0.0f;
};
