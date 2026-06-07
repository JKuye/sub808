#include "CompNode.h"
#include <cmath>

void CompNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    envLevel.fill(0.0f);
    attackCoeff  = (float)(1.0 - std::exp(-1.0 / (0.005 * sr)));
    releaseCoeff = (float)(1.0 - std::exp(-1.0 / (0.100 * sr)));
    cachedAttack = cachedRelease = -1;
}

void CompNode::processWet(juce::AudioBuffer<float>& buffer,
                           juce::AudioProcessorValueTreeState& apvts)
{
    float threshDB  = *apvts.getRawParameterValue("compThresh");
    float ratio     = *apvts.getRawParameterValue("compRatio");
    float attackMs  = *apvts.getRawParameterValue("compAttack");
    float releaseMs = *apvts.getRawParameterValue("compRelease");

    if (attackMs  != cachedAttack)  {
        attackCoeff  = (float)(1.0 - std::exp(-1.0 / (attackMs  * 0.001 * sampleRate)));
        cachedAttack = attackMs;
    }
    if (releaseMs != cachedRelease) {
        releaseCoeff  = (float)(1.0 - std::exp(-1.0 / (releaseMs * 0.001 * sampleRate)));
        cachedRelease = releaseMs;
    }

    float threshLin = juce::Decibels::decibelsToGain(threshDB);
    int N   = buffer.getNumSamples();
    int nch = juce::jmin(buffer.getNumChannels(), 2);

    for (int i = 0; i < N; ++i)
    {
        // Compute gain over all channels (linked)
        float peak = 0.0f;
        for (int ch = 0; ch < nch; ++ch)
            peak = std::max(peak, std::fabs(buffer.getSample(ch, i)));

        float coeff = (peak > envLevel[0]) ? attackCoeff : releaseCoeff;
        envLevel[0] += coeff * (peak - envLevel[0]);

        float gainDB = 0.0f;
        float envDB  = juce::Decibels::gainToDecibels(envLevel[0] + 1e-9f);
        if (envDB > threshDB)
            gainDB = (threshDB - envDB) * (1.0f - 1.0f / ratio);

        float gain = juce::Decibels::decibelsToGain(gainDB);

        for (int ch = 0; ch < nch; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * gain);
    }
}
