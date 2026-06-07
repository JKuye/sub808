#pragma once
#include <JuceHeader.h>

class FXNode
{
public:
    FXNode(const juce::String& nodeID) : id(nodeID) {}
    virtual ~FXNode() = default;

    virtual void prepare(double sampleRate, int blockSize) = 0;
    virtual void processWet(juce::AudioBuffer<float>& buffer,
                             juce::AudioProcessorValueTreeState& apvts) = 0;

    // Standard wet/dry wrapper called by FXGraph
    void process(juce::AudioBuffer<float>& buffer,
                 juce::AudioProcessorValueTreeState& apvts)
    {
        bool bypassed = false;
        if (auto* p = apvts.getRawParameterValue(id + "Bypass"))
            bypassed = (bool)*p;

        if (bypassed) return;

        float wet = 1.0f;
        if (auto* p = apvts.getRawParameterValue(id + "Wet"))
            wet = *p;

        // Copy dry signal
        juce::AudioBuffer<float> dry;
        dry.makeCopyOf(buffer);

        processWet(buffer, apvts);

        // Blend
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* dryPtr = dry.getReadPointer(ch);
            auto* wetPtr = buffer.getWritePointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                wetPtr[i] = dryPtr[i] * (1.0f - wet) + wetPtr[i] * wet;
        }
    }

    void setBypass(bool b) { bypassed = b; }
    void setWet(float w)   { wetLevel = w; }
    const juce::String& getID() const { return id; }

protected:
    juce::String id;
    bool  bypassed = false;
    float wetLevel = 1.0f;
    double sampleRate = 44100.0;
    int    blockSize  = 512;
};
