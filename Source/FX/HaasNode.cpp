#include "HaasNode.h"
#include <cmath>

void HaasNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    maxDelaySamples = (int)(sr * 0.040) + 2; // 40ms max
    for (auto& d : delayLine) d.assign(maxDelaySamples, 0.0f);
    writePos = 0;
    subZ.fill(0.0f);
}

void HaasNode::processWet(juce::AudioBuffer<float>& buffer,
                            juce::AudioProcessorValueTreeState& apvts)
{
    if (buffer.getNumChannels() < 2) return;

    float delayMs  = *apvts.getRawParameterValue("haasDelay");
    float pan      = *apvts.getRawParameterValue("haasPan");

    int delaySamples = (int)(delayMs * (float)sampleRate / 1000.0f);
    delaySamples = juce::jlimit(1, maxDelaySamples - 1, delaySamples);

    // pan < 0.5 = delay left channel, pan > 0.5 = delay right
    int delayedCh = (pan < 0.5f) ? 0 : 1;

    float subCoeff = 1.0f - std::exp(-2.0f * (float)M_PI * 80.0f / (float)sampleRate);

    int N = buffer.getNumSamples();
    auto* L = buffer.getWritePointer(0);
    auto* R = buffer.getWritePointer(1);

    for (int i = 0; i < N; ++i)
    {
        // Store both channels
        delayLine[0][writePos] = L[i];
        delayLine[1][writePos] = R[i];

        int readPos = (writePos - delaySamples + maxDelaySamples) % maxDelaySamples;

        // Sub extraction for mono enforcement
        float subL = subZ[0] + subCoeff * (L[i] - subZ[0]); subZ[0] = subL;
        float subR = subZ[1] + subCoeff * (R[i] - subZ[1]); subZ[1] = subR;

        float hiL = L[i] - subL;
        float hiR = R[i] - subR;

        // Apply Haas delay to high band only
        if (delayedCh == 0)
        {
            int readPos0 = (writePos - delaySamples + maxDelaySamples) % maxDelaySamples;
            hiL = delayLine[0][readPos0];
        }
        else
        {
            int readPos1 = (writePos - delaySamples + maxDelaySamples) % maxDelaySamples;
            hiR = delayLine[1][readPos1];
        }

        // Recombine: sub stays mono (average), highs get Haas
        float subMono = (subL + subR) * 0.5f;
        L[i] = hiL + subMono;
        R[i] = hiR + subMono;

        writePos = (writePos + 1) % maxDelaySamples;
    }
}
