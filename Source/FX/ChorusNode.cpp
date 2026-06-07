#include "ChorusNode.h"
#include <cmath>

void ChorusNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    delayLineSamples = (int)(sr * kMaxDelayMs / 1000.0) + 2;
    for (auto& d : delayLine) { d.assign(delayLineSamples, 0.0f); }
    writePos = 0;
    lfoPhaseL = 0.0f;
    lfoPhaseR = juce::MathConstants<float>::halfPi; // 90° offset for width
}

void ChorusNode::processWet(juce::AudioBuffer<float>& buffer,
                              juce::AudioProcessorValueTreeState& apvts)
{
    float rate  = *apvts.getRawParameterValue("chorusRate");
    float depth = *apvts.getRawParameterValue("chorusDepth");
    float width = *apvts.getRawParameterValue("chorusWidth");

    int N   = buffer.getNumSamples();
    int nch = juce::jmin(buffer.getNumChannels(), 2);

    float lfoInc = rate / (float)sampleRate;

    // Sub LPF cutoff coeff for 80Hz
    float subCoeff = 1.0f - std::exp(-2.0f * (float)M_PI * 80.0f / (float)sampleRate);

    for (int i = 0; i < N; ++i)
    {
        float sinL = std::sin(lfoPhaseL * juce::MathConstants<float>::twoPi);
        float sinR = std::sin(lfoPhaseR * juce::MathConstants<float>::twoPi);

        // Delay modulation range: 5–25ms
        float modL = (5.0f + sinL * 10.0f * depth) * (float)sampleRate / 1000.0f;
        float modR = (5.0f + sinR * 10.0f * depth * width) * (float)sampleRate / 1000.0f;

        for (int ch = 0; ch < nch; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            float x = data[i];

            delayLine[ch][writePos] = x;

            float mod = (ch == 0) ? modL : modR;
            float readF = (float)writePos - mod;
            while (readF < 0) readF += delayLineSamples;

            int r0 = (int)readF % delayLineSamples;
            int r1 = (r0 + 1) % delayLineSamples;
            float frac = readF - (float)(int)readF;
            float delayed = delayLine[ch][r0] + frac * (delayLine[ch][r1] - delayLine[ch][r0]);

            // Keep sub mono: replace sub freq content with dry mono
            float dryLow = subLpf[ch].process(x, subCoeff);
            float wetHigh = delayed - subLpf[ch].z; // approximate high-pass
            data[i] = dryLow + wetHigh + delayed * 0.5f; // blend
        }

        // Advance write position and LFO
        writePos = (writePos + 1) % delayLineSamples;
        lfoPhaseL += lfoInc; if (lfoPhaseL >= 1.0f) lfoPhaseL -= 1.0f;
        lfoPhaseR += lfoInc; if (lfoPhaseR >= 1.0f) lfoPhaseR -= 1.0f;
    }
}
