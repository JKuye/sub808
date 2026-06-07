#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "CustomKnob.h"

class DriveSection : public juce::Component
{
public:
    // Circuit buttons
    juce::TextButton circuitButtons[3];

    // Knobs: Drive, Wet, Blend, Bias, EnvFollow, Output
    CustomKnob knobDrive  { Palette::blue() };
    CustomKnob knobWet    { Palette::blue() };
    CustomKnob knobBlend  { Palette::blue() };
    CustomKnob knobBias   { Palette::blue() };
    CustomKnob knobEnvFlw { Palette::green() };
    CustomKnob knobOutput { Palette::blue() };

    DriveSection()
    {
        const char* labels[] = { "Tube", "Transistor", "Tape" };
        for (int i = 0; i < 3; ++i) {
            circuitButtons[i].setButtonText(labels[i]);
            circuitButtons[i].setClickingTogglesState(true);
            circuitButtons[i].setRadioGroupId(20);
            addAndMakeVisible(circuitButtons[i]);
        }
        circuitButtons[0].setToggleState(true, juce::dontSendNotification);

        addAndMakeVisible(knobDrive);
        addAndMakeVisible(knobWet);
        addAndMakeVisible(knobBlend);
        addAndMakeVisible(knobBias);
        addAndMakeVisible(knobEnvFlw);
        addAndMakeVisible(knobOutput);
    }

    void paint(juce::Graphics& g) override
    {
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::textDim());
        g.drawText("// DRIVE / SATURATION", 10, 4, 200, 14, juce::Justification::centredLeft);

        // Frequency split meter bars
        auto meterArea = juce::Rectangle<int>(
            getWidth() - 100, 25, 90, 15);
        const char* bandNames[] = { "Sub", "Body", "Harm" };
        juce::Colour bandColours[] = { Palette::blue(), Palette::cyan(), Palette::green() };
        for (int i = 0; i < 3; ++i)
        {
            auto bar = meterArea.removeFromTop(4);
            meterArea.removeFromTop(1);
            g.setColour(bandColours[i].withAlpha(0.3f));
            g.fillRect(bar);
            g.setColour(bandColours[i]);
            g.fillRect(bar.withWidth((int)(bar.getWidth() * bandLevels[i])));
        }

        // Knob labels
        const char* kLabels[] = { "Drive", "Wet", "Blend", "Bias", "EnvFlw", "Output" };
        juce::Component* knobs[] = { &knobDrive, &knobWet, &knobBlend,
                                      &knobBias, &knobEnvFlw, &knobOutput };
        for (int i = 0; i < 6; ++i)
        {
            auto kb = knobs[i]->getBounds().toFloat();
            g.setFont(Fonts::getInstance().orbitron(6.0f));
            g.setColour(Palette::textDim());
            g.drawText(kLabels[i], (int)kb.getX()-2, (int)kb.getBottom()+1,
                       (int)kb.getWidth()+4, 10, juce::Justification::centred);
        }
    }

    void resized() override
    {
        // Circuit buttons (left column, stacked)
        for (int i = 0; i < 3; ++i)
            circuitButtons[i].setBounds(8, 22 + i * 28, 74, 24);

        // Knob grid 3×2
        int kx = 90, ky = 22, kw = 34, kh = 34, gap = 6;
        juce::Component* knobs[] = { &knobDrive, &knobWet, &knobBlend,
                                      &knobBias, &knobEnvFlw, &knobOutput };
        for (int i = 0; i < 6; ++i)
        {
            int col = i % 3;
            int row = i / 3;
            knobs[i]->setBounds(kx + col*(kw+gap), ky + row*(kh+14), kw, kh);
        }
    }

    void setBandLevels(float sub, float body, float harm)
    {
        bandLevels[0] = sub; bandLevels[1] = body; bandLevels[2] = harm;
        repaint();
    }

private:
    float bandLevels[3] = { 0.5f, 0.4f, 0.2f };
};
