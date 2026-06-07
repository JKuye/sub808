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
#include "UI/Palette.h"

// Non-interactive overlay: draws scanlines + corner accents over all panels
struct ScanlineOverlay : public juce::Component
{
    ScanlineOverlay() { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        // Scanlines
        g.setColour(juce::Colour(0x0364b4ff));
        for (float y = 0.0f; y < b.getHeight(); y += 4.0f)
            g.drawHorizontalLine((int)y, 0.0f, b.getWidth());
        // Corner accents
        auto drawCorner = [&](float x, float y, float sx, float sy) {
            g.setColour(Palette::blue());
            g.fillRect(x, y, sx * 12.0f, 1.0f);
            g.fillRect(x, y, 1.0f, sy * 12.0f);
        };
        drawCorner(0.f,              0.f,               1.f,  1.f);
        drawCorner(b.getWidth()-1.f, 0.f,              -1.f,  1.f);
        drawCorner(0.f,              b.getHeight()-1.f,  1.f, -1.f);
        drawCorner(b.getWidth()-1.f, b.getHeight()-1.f, -1.f, -1.f);
    }
};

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
    ShellComponent          shell;   // background fill — kept at back
    ScanlineOverlay         overlay; // scanlines + corners — kept at front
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
