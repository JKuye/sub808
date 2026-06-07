#include "LimiterNode.h"
#include <cmath>

void LimiterNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    gainReduction = 1.0f;
    releaseCoeff  = 0.0f;
    cachedRelease = -1.0f;
}

void LimiterNode::processWet(juce::AudioBuffer<float>& buffer,
                               juce::AudioProcessorValueTreeState& apvts)
{
    float ceilingDB  = *apvts.getRawParameterValue("limCeiling");
    float releaseMs  = *apvts.getRawParameterValue("limRelease");

    float ceiling = juce::Decibels::decibelsToGain(ceilingDB);

    if (releaseMs != cachedRelease) {
        releaseCoeff = (float)(1.0 - std::exp(-1.0 / (releaseMs * 0.001 * sampleRate)));
        cachedRelease = releaseMs;
    }

    int N   = buffer.getNumSamples();
    int nch = juce::jmin(buffer.getNumChannels(), 2);

    for (int i = 0; i < N; ++i)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < nch; ++ch)
            peak = std::max(peak, std::fabs(buffer.getSample(ch, i)));

        float desiredGain = (peak > ceiling && peak > 1e-9f) ? ceiling / peak : 1.0f;

        // Instantaneous attack, smooth release
        if (desiredGain < gainReduction)
            gainReduction = desiredGain; // hard clip attack
        else
            gainReduction += releaseCoeff * (desiredGain - gainReduction);

        for (int ch = 0; ch < nch; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * gainReduction);
    }
}
