#include "TransientNode.h"
#include <cmath>

void TransientNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    fastAttack  = (float)(1.0 - std::exp(-1.0 / (0.001 * sr)));
    fastRelease = (float)(1.0 - std::exp(-1.0 / (0.010 * sr)));
    slowAttack  = (float)(1.0 - std::exp(-1.0 / (0.050 * sr)));
    slowRelease = (float)(1.0 - std::exp(-1.0 / (0.200 * sr)));
    fastEnv.fill(0.0f);
    slowEnv.fill(0.0f);
}

void TransientNode::processWet(juce::AudioBuffer<float>& buffer,
                                 juce::AudioProcessorValueTreeState& apvts)
{
    float attack  = *apvts.getRawParameterValue("transAttack");
    float sustain = *apvts.getRawParameterValue("transSustain");

    int N   = buffer.getNumSamples();
    int nch = juce::jmin(buffer.getNumChannels(), 2);

    for (int i = 0; i < N; ++i)
    {
        for (int ch = 0; ch < nch; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            float x = data[i];
            float absX = std::fabs(x);

            // Fast envelope (attack detector)
            float fa = (absX > fastEnv[ch]) ? fastAttack : fastRelease;
            fastEnv[ch] += fa * (absX - fastEnv[ch]);

            // Slow envelope (sustain level)
            float sa = (absX > slowEnv[ch]) ? slowAttack : slowRelease;
            slowEnv[ch] += sa * (absX - slowEnv[ch]);

            // Transient = fast - slow, Sustain = slow
            float transientPart = juce::jmax(0.0f, fastEnv[ch] - slowEnv[ch]);
            float sustainPart   = slowEnv[ch];

            // Compute gain modifier
            float gain = 1.0f;
            if (absX > 1e-6f)
            {
                float transientGain = 1.0f + attack * transientPart / (absX + 1e-6f);
                float sustainGain   = 1.0f + sustain * sustainPart / (absX + 1e-6f);
                gain = transientGain * sustainGain;
            }

            data[i] = x * gain;
        }
    }
}
