#include "MSEqNode.h"
#include <cmath>

void MSEqNode::Biquad::setShelf(bool isHigh, double freq, double gainDB, double sr)
{
    double A  = std::pow(10.0, gainDB / 40.0);
    double w0 = 2.0 * M_PI * freq / sr;
    double cosW = std::cos(w0);
    double sinW = std::sin(w0);
    double S = 1.0;
    double alpha = sinW / 2.0 * std::sqrt((A + 1.0/A) * (1.0/S - 1.0) + 2.0);

    if (!isHigh) // Low shelf
    {
        double a0 =           (A+1) + (A-1)*cosW + 2*std::sqrt(A)*alpha;
        b0 = A*((A+1) - (A-1)*cosW + 2*std::sqrt(A)*alpha) / a0;
        b1 = 2*A*((A-1) - (A+1)*cosW) / a0;
        b2 = A*((A+1) - (A-1)*cosW - 2*std::sqrt(A)*alpha) / a0;
        a1 = -2*((A-1) + (A+1)*cosW) / a0;
        a2 = ((A+1) + (A-1)*cosW - 2*std::sqrt(A)*alpha) / a0;
    }
    else // High shelf
    {
        double a0 = (A+1) - (A-1)*cosW + 2*std::sqrt(A)*alpha;
        b0 = A*((A+1) + (A-1)*cosW + 2*std::sqrt(A)*alpha) / a0;
        b1 = -2*A*((A-1) + (A+1)*cosW) / a0;
        b2 = A*((A+1) + (A-1)*cosW - 2*std::sqrt(A)*alpha) / a0;
        a1 = 2*((A-1) - (A+1)*cosW) / a0;
        a2 = ((A+1) - (A-1)*cosW - 2*std::sqrt(A)*alpha) / a0;
    }
}

void MSEqNode::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;
    loShelf.reset(); hiShelf.reset();
    for (auto& f : subLpf) f.reset();

    // 80Hz LPF for sub mono enforcement
    double w0 = 2.0 * M_PI * 80.0 / sr;
    double cosW = std::cos(w0), sinW = std::sin(w0);
    double alpha = sinW / (2.0 * 0.7071);
    double a0 = 1.0 + alpha;
    for (auto& f : subLpf) {
        f.b0 = (1.0-cosW)/2.0/a0; f.b1 = (1.0-cosW)/a0; f.b2 = (1.0-cosW)/2.0/a0;
        f.a1 = -2.0*cosW/a0; f.a2 = (1.0-alpha)/a0;
    }
}

void MSEqNode::processWet(juce::AudioBuffer<float>& buffer,
                           juce::AudioProcessorValueTreeState& apvts)
{
    if (buffer.getNumChannels() < 2) return;

    float loW = *apvts.getRawParameterValue("mseqLoWidth");
    float hiW = *apvts.getRawParameterValue("mseqHiWidth");

    // Map 0-1 → ±6dB
    float loGainDB = (loW - 0.5f) * 12.0f;
    float hiGainDB = (hiW - 0.5f) * 12.0f;

    if (loGainDB != cachedLoGain) {
        loShelf.setShelf(false, 200.0, (double)loGainDB, sampleRate);
        cachedLoGain = loGainDB;
    }
    if (hiGainDB != cachedHiGain) {
        hiShelf.setShelf(true, 3000.0, (double)hiGainDB, sampleRate);
        cachedHiGain = hiGainDB;
    }

    int N = buffer.getNumSamples();
    auto* L = buffer.getWritePointer(0);
    auto* R = buffer.getWritePointer(1);

    for (int i = 0; i < N; ++i)
    {
        float l = L[i], r = R[i];

        // MS encode
        float mid  = (l + r) * 0.5f;
        float side = (l - r) * 0.5f;

        // Extract sub component for mono enforcement
        float subL = subLpf[0].process(l);
        float subR = subLpf[1].process(r);
        float subMid = (subL + subR) * 0.5f;

        // Apply shelf EQ to side channel only
        side = loShelf.process(side);
        side = hiShelf.process(side);

        // Force sub mono by zeroing sub-range side
        // (approximation: scale side contribution at sub frequencies)
        // We do this by blending: sub is already mid-only via subMid
        float sidePlusSub = side; // side already processed

        // MS decode
        float newL = mid + sidePlusSub;
        float newR = mid - sidePlusSub;

        // Enforce sub mono: below 80Hz, output only the mid signal
        newL = (newL - subL) + subMid;
        newR = (newR - subR) + subMid;

        L[i] = newL;
        R[i] = newR;
    }
}
