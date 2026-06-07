#include "BitcrusherNode.h"
#include <cmath>

void BitcrusherNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    sampleHold.fill(0.0f);
    samplePhase.fill(0.0f);
}

void BitcrusherNode::processWet(juce::AudioBuffer<float>& buffer,
                                  juce::AudioProcessorValueTreeState& apvts)
{
    float bits     = *apvts.getRawParameterValue("crushBits");
    float rateRed  = *apvts.getRawParameterValue("crushRate");

    float levels   = std::pow(2.0f, bits);
    // rateRed=0 means no reduction, rateRed=1 means maximum reduction
    float phaseInc = 1.0f - rateRed * 0.95f; // inc per sample (0.05–1.0)

    int N   = buffer.getNumSamples();
    int nch = juce::jmin(buffer.getNumChannels(), 2);

    for (int i = 0; i < N; ++i)
    {
        for (int ch = 0; ch < nch; ++ch)
        {
            float* data = buffer.getWritePointer(ch);

            // Sample rate reduction
            samplePhase[ch] += phaseInc;
            if (samplePhase[ch] >= 1.0f) {
                samplePhase[ch] -= 1.0f;
                // Bit depth reduction
                sampleHold[ch] = std::round(data[i] * levels) / levels;
            }
            data[i] = sampleHold[ch];
        }
    }
}
