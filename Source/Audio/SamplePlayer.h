#pragma once
#include <JuceHeader.h>
#include "PitchEnvelope.h"
#include "MorphEngine.h"

class SamplePlayer
{
public:
    SamplePlayer();
    ~SamplePlayer() = default;

    void prepare(double sampleRate, int blockSize,
                 juce::AudioProcessorValueTreeState& apvts);
    void process(juce::AudioBuffer<float>& output,
                 juce::AudioProcessorValueTreeState& apvts);

    void noteOn(int midiNote, float velocity, bool isLegato);
    void noteOff();

    bool loadSampleA(const juce::File& file);
    bool loadSampleB(const juce::File& file);
    bool loadSampleFromBase64(const juce::String& b64, bool isSampleB);

    juce::String getSampleStateA() const;
    juce::String getSampleStateB() const;

    float getNormalisedPosition() const { return normalisedPosition.load(); }
    bool  hasSampleA() const            { return bufferA.getNumSamples() > 0; }

    struct SampleInfo {
        juce::String name;
        double sampleRate = 0.0;
        int bitDepth = 16;
        double lengthSeconds = 0.0;
        int detectedRootNote = 54;
    };
    SampleInfo infoA, infoB;

    // Read-only buffer access for waveform display (call only from UI thread)
    const juce::AudioBuffer<float>& getSampleBufferA() const { return bufferA; }

private:
    void detectRootNote(juce::AudioBuffer<float>& buf, double sr, SampleInfo& info);
    float computePlaybackRate(int midiNote, int rootNote, float pitchShiftSemitones) const;

    double sampleRate = 44100.0;

    // Protected by bufferLock — audio thread reads, UI thread writes
    juce::AudioBuffer<float> bufferA, bufferB;
    juce::SpinLock bufferLock;

    juce::AudioFormatManager formatManager;

    double readPosA = 0.0;
    double readPosB = 0.0;
    bool   playing  = false;
    int    currentNote = -1;
    float  currentVelocity = 0.0f;

    PitchEnvelope pitchEnv;
    MorphEngine   morphEngine;

    std::atomic<float> normalisedPosition { 0.0f };

    juce::MemoryBlock rawDataA, rawDataB;
    juce::AudioProcessorValueTreeState* apvts_ptr = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SamplePlayer)
};
