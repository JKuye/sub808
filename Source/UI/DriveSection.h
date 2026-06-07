#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "CustomKnob.h"
#include "Sub808LookAndFeel.h"

class DriveSection : public juce::Component
{
public:
    juce::TextButton circuitButtons[3];

    CustomKnob knobDrive  { Palette::blue()  };
    CustomKnob knobWet    { Palette::blue()  };
    CustomKnob knobBlend  { Palette::blue()  };
    CustomKnob knobBias   { Palette::blue()  };
    CustomKnob knobEnvFlw { Palette::green() };
    CustomKnob knobOutput { Palette::blue()  };

    DriveSection()
    {
        const char* labels[] = { "Tube", "Transistor", "Tape" };
        for (int i = 0; i < 3; ++i)
        {
            circuitButtons[i].setButtonText(labels[i]);
            circuitButtons[i].setClickingTogglesState(true);
            circuitButtons[i].setRadioGroupId(20);
            circuitButtons[i].setLookAndFeel(&lnf);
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

    ~DriveSection() override
    {
        for (auto& b : circuitButtons)
            b.setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::panel2());
        g.fillRect(getLocalBounds());
        g.setColour(Palette::border());
        g.drawRect(getLocalBounds().toFloat(), 1.0f);

        // Header
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::blueDim());
        g.drawText("//", 10, 5, 18, 12, juce::Justification::centredLeft);
        g.setColour(Palette::textDim());
        g.drawText("DRIVE / SATURATION", 26, 5, 180, 12, juce::Justification::centredLeft);
        g.setColour(Palette::border());
        g.drawHorizontalLine(18, 190.0f, (float)getWidth() - 120.0f);

        // Knob labels
        const char* kLabels[] = { "Drive", "Wet", "Blend", "Bias", "EnvFlw", "Output" };
        CustomKnob* knobs[] = { &knobDrive, &knobWet, &knobBlend,
                                  &knobBias, &knobEnvFlw, &knobOutput };
        g.setFont(Fonts::getInstance().orbitron(6.0f));
        for (int i = 0; i < 6; ++i)
        {
            auto kb = knobs[i]->getBounds();
            g.setColour(Palette::textDim());
            g.drawText(kLabels[i],
                       kb.getX() - 4, kb.getBottom() + 2,
                       kb.getWidth() + 8, 10,
                       juce::Justification::centred);
        }

        // Frequency band meters (top right)
        auto meterArea = juce::Rectangle<int>(getWidth() - 110, 24, 100, 20);
        const char* bandNames[]   = { "Sub", "Body", "Harm" };
        juce::Colour bandColours[] = { Palette::blue(), Palette::cyan(), Palette::green() };
        for (int i = 0; i < 3; ++i)
        {
            auto bar = meterArea.removeFromTop(5);
            meterArea.removeFromTop(2);
            g.setColour(bandColours[i].withAlpha(0.2f));
            g.fillRoundedRectangle(bar.toFloat(), 1.0f);
            g.setColour(bandColours[i]);
            g.fillRoundedRectangle(bar.withWidth((int)(bar.getWidth() * bandLevels[i])).toFloat(), 1.0f);
            g.setFont(Fonts::getInstance().orbitron(5.5f));
            g.setColour(bandColours[i].withAlpha(0.6f));
            g.drawText(bandNames[i], bar.getRight() + 3, bar.getY(), 30, bar.getHeight(),
                       juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        area.removeFromTop(22);

        // Circuit buttons: fixed left column (90px wide)
        auto circuitArea = area.removeFromLeft(90);
        int btnH = juce::jmin(28, circuitArea.getHeight() / 3 - 2);
        for (int i = 0; i < 3; ++i)
            circuitButtons[i].setBounds(circuitArea.removeFromTop(btnH + 2)
                                         .withTrimmedBottom(2));

        area.removeFromLeft(14);

        // Knob grid 3×2 spread across remaining space
        int cols = 3;
        int kw = 38, kh = 38;
        int colSpacing = juce::jmax(8, (area.getWidth() - 120 - cols * kw) / (cols - 1));

        CustomKnob* knobs[] = { &knobDrive, &knobWet, &knobBlend,
                                  &knobBias, &knobEnvFlw, &knobOutput };

        int rowGap = juce::jmax(0, (area.getHeight() - 2*kh - 16) / 2);
        for (int i = 0; i < 6; ++i)
        {
            int col = i % cols;
            int row = i / cols;
            int x = area.getX() + col * (kw + colSpacing);
            int y = area.getY() + row * (kh + 16 + rowGap);
            knobs[i]->setBounds(x, y, kw, kh);
        }
    }

    void setBandLevels(float sub, float body, float harm)
    {
        bandLevels[0] = sub; bandLevels[1] = body; bandLevels[2] = harm;
        repaint();
    }

private:
    Sub808LookAndFeel lnf;
    float bandLevels[3] = { 0.6f, 0.4f, 0.2f };
};
