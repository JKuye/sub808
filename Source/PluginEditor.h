#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/ShellComponent.h"
#include "UI/HeaderComponent.h"
#include "UI/LeftPanel.h"
#include "UI/PitchEnvelopeSection.h"
#include "UI/DriveSection.h"
#include "UI/FXChainStrip.h"
#include "UI/BottomBar.h"

class SUB808AudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit SUB808AudioProcessorEditor(SUB808AudioProcessor&);
    ~SUB808AudioProcessorEditor() override;

    void paint(juce::Graphics&) override {}
    void resized() override;

private:
    void timerCallback() override;
    void setupAttachments();
    void loadSample(bool isSampleB);
    juce::String midiNoteToString(int note) const;

    SUB808AudioProcessor& processor;

    // Layout components
    ShellComponent          shell;
    HeaderComponent         header;
    LeftPanel               leftPanel;
    PitchEnvelopeSection    pitchSection;
    DriveSection            driveSection;
    FXChainStrip            fxStrip;
    BottomBar               bottomBar;

    // APVTS attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SUB808AudioProcessorEditor)
};
