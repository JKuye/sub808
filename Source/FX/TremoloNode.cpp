#include "TremoloNode.h"
#include <cmath>

// Division table: beats per cycle for each enum index
// 0=1/16, 1=1/8, 2=1/4, 3=1/2, 4=1 bar (4 beats)
static constexpr float kBeatsPerCycle[] = { 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };

void TremoloNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    phase = 0.0f;
}

void TremoloNode::processWet(juce::AudioBuffer<float>& buffer,
                               juce::AudioProcessorValueTreeState& apvts)
{
    int   rateIdx = juce::jlimit(0, 4, (int)*apvts.getRawParameterValue("tremoloRate"));
    float depth   = *apvts.getRawParameterValue("tremoloDepth");

    float beatsPerCycle = kBeatsPerCycle[rateIdx];
    float hz = (float)(hostBPM / (60.0 * beatsPerCycle));
    float phaseInc = hz / (float)sampleRate;

    int N   = buffer.getNumSamples();
    int nch = buffer.getNumChannels();

    for (int i = 0; i < N; ++i)
    {
        float lfo  = 0.5f + 0.5f * std::sin(phase * juce::MathConstants<float>::twoPi);
        float gain = 1.0f - depth * (1.0f - lfo);

        for (int ch = 0; ch < nch; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * gain);

        phase += phaseInc;
        if (phase >= 1.0f) phase -= 1.0f;
    }
}
