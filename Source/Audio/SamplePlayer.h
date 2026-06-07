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

    // Sample metadata
    struct SampleInfo {
        juce::String name;
        double sampleRate = 0.0;
        int bitDepth = 16;
        double lengthSeconds = 0.0;
        int detectedRootNote = 54; // F#2
    };
    SampleInfo infoA, infoB;

private:
    void detectRootNote(juce::AudioBuffer<float>& buf, double sr, SampleInfo& info);
    float computePlaybackRate(int midiNote, int rootNote,
                              float pitchShiftSemitones) const;

    double sampleRate = 44100.0;

    juce::AudioBuffer<float> bufferA, bufferB;
    juce::AudioFormatManager formatManager;

    // Playback state
    double readPosA = 0.0;
    double readPosB = 0.0;
    bool playing = false;
    int currentNote = -1;
    float currentVelocity = 0.0f;

    PitchEnvelope pitchEnv;
    MorphEngine morphEngine;

    std::atomic<float> normalisedPosition { 0.0f };

    // For base64 embed/restore
    juce::MemoryBlock rawDataA, rawDataB;

    // Cached apvts pointer set in prepare()
    juce::AudioProcessorValueTreeState* apvts_ptr = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SamplePlayer)

public:
    // Read-only buffer access for waveform display
    const juce::AudioBuffer<float>& getSampleBufferA() const { return bufferA; }
    const juce::AudioBuffer<float>& getSampleBufferB() const { return bufferB; }
};
