#pragma once
#include <JuceHeader.h>
#include <array>

class DriveProcessor
{
public:
    DriveProcessor();

    void prepare(double sampleRate, int blockSize);
    void process(juce::AudioBuffer<float>& buffer,
                 juce::AudioProcessorValueTreeState& apvts);

private:
    // 4th-order Linkwitz-Riley crossover (2× 2nd-order biquads in series)
    struct Biquad {
        double b0=1, b1=0, b2=0, a1=0, a2=0;
        double z1=0, z2=0;
        float processSample(float x) noexcept {
            double y = b0*x + z1;
            z1 = b1*x - a1*y + z2;
            z2 = b2*x - a2*y;
            return (float)y;
        }
        void reset() { z1=z2=0; }
    };

    void computeLRCoeffs(double freq, double sr);
    float applyCircuit(float x, int circuit, float drive, float bias) noexcept;

    // 2 channels × 2 stages for LPF and HPF
    std::array<Biquad, 2> lpf1, lpf2; // low band (2 stages per channel)
    std::array<Biquad, 2> hpf1, hpf2;

    // DC blocker for transistor circuit
    std::array<Biquad, 2> dcBlock;

    // Envelope follower
    std::array<float, 2> envFollower { 0.0f, 0.0f };
    float envAttackCoeff  = 0.0f;
    float envReleaseCoeff = 0.0f;

    std::atomic<double> crossoverFreq { 80.0 };
    double currentCrossover = -1.0;
    double sampleRate = 44100.0;
};
