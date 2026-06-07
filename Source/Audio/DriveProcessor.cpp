#include "DriveProcessor.h"
#include <cmath>

DriveProcessor::DriveProcessor()
{
    for (auto& b : dcBlock) {
        // 5Hz high-pass for DC removal
        b.b0 = 1.0; b.b1 = -1.0; b.b2 = 0.0;
        b.a1 = -0.9997; b.a2 = 0.0;
    }
}

void DriveProcessor::prepare(double sr, int /*blockSize*/)
{
    sampleRate = sr;

    // Envelope follower time constants
    envAttackCoeff  = (float)(1.0 - std::exp(-1.0 / (0.0005 * sr))); // 0.5ms
    envReleaseCoeff = (float)(1.0 - std::exp(-1.0 / (0.050  * sr))); // 50ms

    computeLRCoeffs(crossoverFreq.load(), sr);
    for (auto& b : lpf1) b.reset();
    for (auto& b : lpf2) b.reset();
    for (auto& b : hpf1) b.reset();
    for (auto& b : hpf2) b.reset();
    for (auto& b : dcBlock) b.reset();
    envFollower.fill(0.0f);
}

void DriveProcessor::computeLRCoeffs(double freq, double sr)
{
    // 2nd-order Butterworth LPF/HPF, applied twice for 4th-order LR
    double w0  = 2.0 * M_PI * freq / sr;
    double cosW = std::cos(w0);
    double sinW = std::sin(w0);
    double Q   = 0.7071067811865476; // 1/sqrt(2) for Butterworth
    double alpha = sinW / (2.0 * Q);

    // LPF coefficients
    double b0l = (1.0 - cosW) / 2.0;
    double b1l =  1.0 - cosW;
    double b2l = (1.0 - cosW) / 2.0;
    double a0l =  1.0 + alpha;
    double a1l = -2.0 * cosW;
    double a2l =  1.0 - alpha;

    // HPF coefficients
    double b0h =  (1.0 + cosW) / 2.0;
    double b1h = -(1.0 + cosW);
    double b2h =  (1.0 + cosW) / 2.0;
    double a0h =   1.0 + alpha;
    double a1h =  -2.0 * cosW;
    double a2h =   1.0 - alpha;

    for (int ch = 0; ch < 2; ++ch)
    {
        lpf1[ch].b0 = b0l/a0l; lpf1[ch].b1 = b1l/a0l; lpf1[ch].b2 = b2l/a0l;
        lpf1[ch].a1 = a1l/a0l; lpf1[ch].a2 = a2l/a0l;
        lpf2[ch] = lpf1[ch]; // identical stages

        hpf1[ch].b0 = b0h/a0h; hpf1[ch].b1 = b1h/a0h; hpf1[ch].b2 = b2h/a0h;
        hpf1[ch].a1 = a1h/a0h; hpf1[ch].a2 = a2h/a0h;
        hpf2[ch] = hpf1[ch];
    }
    currentCrossover = freq;
}

float DriveProcessor::applyCircuit(float x, int circuit,
                                    float drive, float bias) noexcept
{
    switch (circuit)
    {
        case 0: // Tube — tanh soft clip
        {
            float g = 1.0f + drive * 9.0f;
            float tg = std::tanh(g);
            return std::tanh(g * x) / tg;
        }
        case 1: // Transistor — asymmetric, hard knee
        {
            float g = 1.0f + drive * 9.0f;
            float xb = x + bias;
            float y = xb / std::pow(1.0f + std::pow(std::fabs(g * xb), 0.8f), 1.0f);
            return y;
        }
        case 2: // Tape — bounded soft saturator
        {
            float g = 1.0f + drive * 6.0f;
            float gx = g * x;
            return gx / std::sqrt(1.0f + gx * gx);
        }
        default: return x;
    }
}

void DriveProcessor::process(juce::AudioBuffer<float>& buffer,
                               juce::AudioProcessorValueTreeState& apvts)
{
    int numSamples  = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();

    int   circuit   = (int)*apvts.getRawParameterValue("driveCircuit");
    float drive     = *apvts.getRawParameterValue("driveAmount");
    float wet       = *apvts.getRawParameterValue("driveWet");
    float blend     = *apvts.getRawParameterValue("driveBlend");
    float bias      = *apvts.getRawParameterValue("driveBias");
    bool  envFollow = (bool)*apvts.getRawParameterValue("driveEnvFollow");
    float outputDB  = *apvts.getRawParameterValue("driveOutput");
    float crossFreq = *apvts.getRawParameterValue("driveCrossover");
    float outputGain = juce::Decibels::decibelsToGain(outputDB);

    // Update crossover coefficients atomically at block start
    if (std::fabs(crossFreq - currentCrossover) > 0.5)
        computeLRCoeffs((double)crossFreq, sampleRate);

    for (int ch = 0; ch < numChannels && ch < 2; ++ch)
    {
        float* data = buffer.getWritePointer(ch);

        for (int i = 0; i < numSamples; ++i)
        {
            float x = data[i];

            // Envelope follower
            float absX = std::fabs(x);
            if (absX > envFollower[ch])
                envFollower[ch] += envAttackCoeff  * (absX - envFollower[ch]);
            else
                envFollower[ch] += envReleaseCoeff * (absX - envFollower[ch]);

            float effectiveDrive = drive;
            if (envFollow)
                effectiveDrive = juce::jlimit(0.0f, 1.0f, drive * (1.0f + envFollower[ch] * 0.6f));

            // Band split (4th-order LR = two 2nd-order stages each)
            float low = lpf2[ch].processSample(lpf1[ch].processSample(x));
            float high = hpf2[ch].processSample(hpf1[ch].processSample(x));

            // Saturate high band
            float satHigh = applyCircuit(high, circuit, effectiveDrive, bias);

            // DC block for transistor
            if (circuit == 1)
                satHigh = dcBlock[ch].processSample(satHigh);

            // Tape HF rolloff: simple 1-pole LPF at 8kHz
            if (circuit == 2)
            {
                static thread_local float tape_z[2] = {0.f, 0.f};
                float fc = (float)(8000.0 / sampleRate);
                float coeff = 1.0f - std::exp(-2.0f * (float)M_PI * fc);
                tape_z[ch] += coeff * (satHigh - tape_z[ch]);
                satHigh = tape_z[ch];
            }

            // driveWet: mix saturated vs clean high band
            float highOut = high * (1.0f - wet) + satHigh * wet;

            // driveBlend: sum low band back in
            float out = highOut + low * blend;

            data[i] = out * outputGain;
        }
    }
}
