#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <random>

class PitchEnvelope
{
public:
    PitchEnvelope();

    void prepare(double sampleRate);
    void noteOn(float velocityNorm, bool isLegato,
                float depthSemitones, float timeSamples,
                float curveShape, float velDepth,
                bool glideEnabled, float prevEnvValue);
    void noteOff();

    // Returns pitch shift in semitones for this sample
    float processSample(float depthSemitones, float timeSamples,
                        float curveShape, float velDepth,
                        float shimmerAmount, float fineCents);

    float getCurrentValue() const { return currentValue; }
    bool isActive() const { return active; }

private:
    float evaluateCurve(float u, float curveShape) const;

    double sampleRate = 44100.0;
    double t = 0.0;           // elapsed samples
    float startValue = 1.0f;  // for glide: start from here
    float currentValue = 0.0f;
    float velocityScale = 1.0f;
    bool active = false;

    // Shimmer LFO
    float shimmerPhase = 0.0f;
    float shimmerRate = 0.5f;

    std::mt19937 rng { std::random_device{}() };
};
