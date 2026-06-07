#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "WaveformDisplay.h"
#include "SectionHeader.h"

class LeftPanel : public juce::Component
{
public:
    std::function<void(bool)> onLoadSample; // true = Sample B

    WaveformDisplay waveformDisplay;

    LeftPanel()
    {
        addAndMakeVisible(waveformDisplay);

        loadButtonA.setButtonText("LOAD SAMPLE A");
        loadButtonA.onClick = [this] { if (onLoadSample) onLoadSample(false); };
        addAndMakeVisible(loadButtonA);

        loadButtonB.setButtonText("LOAD SAMPLE B");
        loadButtonB.onClick = [this] { if (onLoadSample) onLoadSample(true); };
        addAndMakeVisible(loadButtonB);

        // Playback direction
        for (int i = 0; i < 3; ++i) {
            const char* labels[] = { "Fwd", "Rev", "Ping" };
            dirButtons[i].setButtonText(labels[i]);
            dirButtons[i].setClickingTogglesState(true);
            dirButtons[i].setRadioGroupId(10);
            addAndMakeVisible(dirButtons[i]);
        }
        dirButtons[0].setToggleState(true, juce::dontSendNotification);

        // Loop mode
        for (int i = 0; i < 3; ++i) {
            const char* labels[] = { "One-shot", "Loop", "Gate" };
            loopButtons[i].setButtonText(labels[i]);
            loopButtons[i].setClickingTogglesState(true);
            loopButtons[i].setRadioGroupId(11);
            addAndMakeVisible(loopButtons[i]);
        }
        loopButtons[0].setToggleState(true, juce::dontSendNotification);

        // Trigger
        for (int i = 0; i < 2; ++i) {
            const char* labels[] = { "Retrig", "Legato" };
            trigButtons[i].setButtonText(labels[i]);
            trigButtons[i].setClickingTogglesState(true);
            trigButtons[i].setRadioGroupId(12);
            addAndMakeVisible(trigButtons[i]);
        }
        trigButtons[0].setToggleState(true, juce::dontSendNotification);

        // Morph slider
        morphSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        morphSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        morphSlider.setRange(0.0, 1.0);
        addAndMakeVisible(morphSlider);

        // Root note display
        rootLabel.setFont(Fonts::getInstance().orbitronBlack(44.0f));
        rootLabel.setColour(juce::Label::textColourId, Palette::blue());
        rootLabel.setJustificationType(juce::Justification::centred);
        rootLabel.setText("F#2", juce::dontSendNotification);
        addAndMakeVisible(rootLabel);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::border());
        g.drawVerticalLine(getWidth() - 1, 0.0f, (float)getHeight());

        // Sample info grid (2×2) — use cached int rect converted to float
        auto grid = infoGrid.toFloat();
        auto topLeft  = grid.removeFromLeft(grid.getWidth()/2.0f).removeFromTop(grid.getHeight()/2.0f);
        drawInfoCell(g, topLeft, "ROOT", rootNoteName, Palette::blue());
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(8);
        waveformDisplay.setBounds(area.removeFromTop(72));
        area.removeFromTop(4);

        // Info cells 2x2
        auto infoArea = area.removeFromTop(44);
        infoGrid = infoArea;
        area.removeFromTop(4);

        loadButtonA.setBounds(area.removeFromTop(22));
        area.removeFromTop(2);
        loadButtonB.setBounds(area.removeFromTop(22));
        area.removeFromTop(6);

        // Playback controls
        auto dirRow = area.removeFromTop(20);
        int bw = dirRow.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
            dirButtons[i].setBounds(dirRow.removeFromLeft(bw));
        area.removeFromTop(2);

        auto loopRow = area.removeFromTop(20);
        for (int i = 0; i < 3; ++i)
            loopButtons[i].setBounds(loopRow.removeFromLeft(bw));
        area.removeFromTop(2);

        auto trigRow = area.removeFromTop(20);
        for (int i = 0; i < 2; ++i)
            trigButtons[i].setBounds(trigRow.removeFromLeft(trigRow.getWidth()/2));
        area.removeFromTop(6);

        morphSlider.setBounds(area.removeFromTop(24));
        area.removeFromTop(6);

        rootLabel.setBounds(area.removeFromTop(56));
    }

    // Attach APVTS listeners externally
    juce::Slider& getMorphSlider() { return morphSlider; }
    juce::TextButton& getDirButton(int i) { return dirButtons[i]; }
    juce::TextButton& getLoopButton(int i) { return loopButtons[i]; }
    juce::TextButton& getTrigButton(int i) { return trigButtons[i]; }

    void setRootNoteName(const juce::String& name)
    {
        rootNoteName = name;
        rootLabel.setText(name, juce::dontSendNotification);
    }

private:
    void drawInfoCell(juce::Graphics& g, juce::Rectangle<float> bounds,
                      const juce::String& label, const juce::String& value,
                      juce::Colour colour)
    {
        g.setColour(juce::Colour(0xff040c16));
        g.fillRect(bounds.reduced(1.0f));
        g.setColour(colour);
        g.setFont(Fonts::getInstance().orbitronBold(12.0f));
        g.drawText(value, bounds.reduced(4.0f), juce::Justification::centred);
        g.setColour(Palette::textDim());
        g.setFont(Fonts::getInstance().orbitron(6.0f));
        g.drawText(label, bounds.removeFromBottom(12.0f), juce::Justification::centredBottom);
    }

    juce::TextButton loadButtonA, loadButtonB;
    juce::TextButton dirButtons[3];
    juce::TextButton loopButtons[3];
    juce::TextButton trigButtons[2];
    juce::Slider morphSlider;
    juce::Label rootLabel;

    juce::Rectangle<int> infoGrid;
    juce::String rootNoteName = "F#2";
};
