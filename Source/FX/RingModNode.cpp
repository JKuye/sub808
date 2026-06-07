#include "RingModNode.h"
#include <cmath>

void RingModNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    phase = 0.0f;
}

void RingModNode::processWet(juce::AudioBuffer<float>& buffer,
                               juce::AudioProcessorValueTreeState& apvts)
{
    float freq  = *apvts.getRawParameterValue("ringFreq");
    bool  track = (bool)*apvts.getRawParameterValue("ringTrack");

    // If track, freq is set from outside (root note tracking is wired in processor)
    juce::ignoreUnused(track);

    float phaseInc = freq / (float)sampleRate;
    int N   = buffer.getNumSamples();
    int nch = buffer.getNumChannels();

    for (int i = 0; i < N; ++i)
    {
        float carrier = std::sin(phase * juce::MathConstants<float>::twoPi);
        for (int ch = 0; ch < nch; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * carrier);
        phase += phaseInc;
        if (phase >= 1.0f) phase -= 1.0f;
    }
}
