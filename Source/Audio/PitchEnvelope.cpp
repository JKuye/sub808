#include "PitchEnvelope.h"

PitchEnvelope::PitchEnvelope()
{
    std::uniform_real_distribution<float> dist(0.3f, 0.8f);
    shimmerRate = dist(rng);
}

void PitchEnvelope::prepare(double sr)
{
    sampleRate = sr;
}

void PitchEnvelope::noteOn(float velocityNorm, bool isLegato,
                            float /*depthSemitones*/, float /*timeSamples*/,
                            float /*curveShape*/, float velDepth,
                            bool glideEnabled, float prevEnvValue)
{
    velocityScale = 1.0f - velDepth + velDepth * velocityNorm;

    if (glideEnabled && isLegato)
        startValue = prevEnvValue;
    else
        startValue = 1.0f;

    t = 0.0;
    active = true;

    // Randomise shimmer rate each note
    std::uniform_real_distribution<float> dist(0.3f, 0.8f);
    shimmerRate = dist(rng);
    shimmerPhase = 0.0f;
}

void PitchEnvelope::noteOff()
{
    active = false;
}

float PitchEnvelope::evaluateCurve(float u, float curveShape) const
{
    // Three anchors: 0.0=log, 0.5=linear, 1.0=exp
    // u in [0,1], returns envelope value in [0,1]
    u = juce::jlimit(0.0f, 1.0f, u);

    auto logCurve = [](float x) -> float {
        constexpr float k = 9.0f;
        return 1.0f - std::log(1.0f + k * x) / std::log(1.0f + k);
    };
    auto linCurve = [](float x) -> float {
        return 1.0f - x;
    };
    auto expCurve = [](float x) -> float {
        constexpr float k = 5.0f;
        // exp(-k*u) rescaled so env(0)=1 and env(1)=0
        float raw = std::exp(-k * x);
        float norm = (raw - std::exp(-k)) / (1.0f - std::exp(-k));
        return juce::jlimit(0.0f, 1.0f, norm);
    };

    if (curveShape <= 0.5f)
    {
        float blend = curveShape / 0.5f; // 0→1 across log↔linear
        return logCurve(u) * (1.0f - blend) + linCurve(u) * blend;
    }
    else
    {
        float blend = (curveShape - 0.5f) / 0.5f; // 0→1 across linear↔exp
        return linCurve(u) * (1.0f - blend) + expCurve(u) * blend;
    }
}

float PitchEnvelope::processSample(float depthSemitones, float timeMs,
                                    float curveShape, float velDepth,
                                    float shimmerAmount, float fineCents)
{
    float pitchShiftSemitones = 0.0f;

    if (active)
    {
        float timeSamples = (timeMs / 1000.0f) * (float)sampleRate;

        if (timeSamples > 0.0f && t < (double)timeSamples)
        {
            float u = (float)(t / (double)timeSamples);
            float env = evaluateCurve(u, curveShape);

            // If glide, blend from startValue (prev position) toward full env
            float blendedEnv = startValue + (1.0f - startValue) * (1.0f - env);
            blendedEnv = juce::jlimit(0.0f, 1.0f, blendedEnv);
            // Actually: envelope decays from 1 toward 0, glide starts from prevEnvValue
            // So env at t=0 is startValue, decaying to 0
            blendedEnv = startValue * env;

            velocityScale = 1.0f - velDepth + velDepth * velocityScale;
            pitchShiftSemitones = depthSemitones * blendedEnv * velocityScale;
            currentValue = blendedEnv;

            t += 1.0;
        }
        else
        {
            currentValue = 0.0f;
            pitchShiftSemitones = 0.0f;
        }
    }

    // Shimmer LFO
    float shimmer = shimmerAmount * 0.15f * std::sin(shimmerPhase * juce::MathConstants<float>::twoPi);
    shimmerPhase += shimmerRate / (float)sampleRate;
    if (shimmerPhase >= 1.0f) shimmerPhase -= 1.0f;

    pitchShiftSemitones += shimmer;
    pitchShiftSemitones += fineCents / 100.0f;

    return pitchShiftSemitones;
}
