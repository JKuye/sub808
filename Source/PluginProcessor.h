#pragma once
#include <JuceHeader.h>
#include "Audio/SamplePlayer.h"
#include "Audio/DriveProcessor.h"
#include "FX/FXGraph.h"

class SUB808AudioProcessor : public juce::AudioProcessor,
                              public juce::AudioProcessorValueTreeState::Listener
{
public:
    SUB808AudioProcessor();
    ~SUB808AudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SUB-808"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void parameterChanged(const juce::String& paramID, float newValue) override;

    // APVTS
    juce::AudioProcessorValueTreeState apvts;

    // Sub-processors (public for editor access)
    SamplePlayer samplePlayer;
    DriveProcessor driveProcessor;
    FXGraph fxGraph;

    // Thread-safe metrics for UI
    std::atomic<float> playbackPosition { 0.0f };
    std::atomic<float> vuLevel { 0.0f };
    std::atomic<float> cpuLoad { 0.0f };
    std::atomic<float> detectedPitchHz { 0.0f };

    // Genre preset application
    void applyGenrePreset(int genre); // 0=Trap, 1=Drill, 2=Jungle

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void handleMidiNote(const juce::MidiMessage& msg);

    int currentMidiNote = -1;
    float currentVelocity = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SUB808AudioProcessor)
};
