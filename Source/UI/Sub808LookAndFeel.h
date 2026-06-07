#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"

// Dark pill-button look matching the Cryo UI spec
class Sub808LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Sub808LookAndFeel()
    {
        setColour(juce::TextButton::buttonColourId,         Palette::panel());
        setColour(juce::TextButton::buttonOnColourId,       Palette::blue().withAlpha(0.15f));
        setColour(juce::TextButton::textColourOffId,        Palette::textDim());
        setColour(juce::TextButton::textColourOnId,         Palette::blue());
        setColour(juce::ComboBox::backgroundColourId,       Palette::panel2());
        setColour(juce::ComboBox::textColourId,             Palette::text());
        setColour(juce::ComboBox::outlineColourId,          Palette::border());
        setColour(juce::Label::textColourId,                Palette::text());
    }

    void drawButtonBackground(juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& /*bg*/,
                               bool isHighlighted,
                               bool isDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced(0.5f);
        bool on = button.getToggleState();

        // Fill
        if (on)
            g.setColour(Palette::blue().withAlpha(0.12f));
        else if (isHighlighted || isDown)
            g.setColour(Palette::borderHi().withAlpha(0.4f));
        else
            g.setColour(Palette::panel2());
        g.fillRoundedRectangle(b, 2.0f);

        // Border
        g.setColour(on ? Palette::blue().withAlpha(0.6f) : Palette::border());
        g.drawRoundedRectangle(b, 2.0f, 1.0f);

        // Active left accent bar
        if (on)
        {
            g.setColour(Palette::blue());
            g.fillRoundedRectangle(b.getX(), b.getY() + 3.0f, 2.0f, b.getHeight() - 6.0f, 1.0f);
        }
    }

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool /*isHighlighted*/, bool /*isDown*/) override
    {
        bool on = button.getToggleState();
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(on ? Palette::blue() : Palette::textDim());
        g.drawFittedText(button.getButtonText().toUpperCase(),
                         button.getLocalBounds().reduced(4, 2),
                         juce::Justification::centred, 1,
                         0.9f);
    }

    // Slider (for wet sliders in FX strip)
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h,
                          float sliderPos, float /*minPos*/, float /*maxPos*/,
                          juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        float trackY = y + h * 0.5f;
        float filled = sliderPos - x;

        // Track background
        g.setColour(Palette::border());
        g.fillRoundedRectangle((float)x, trackY - 1.5f, (float)w, 3.0f, 1.5f);

        // Filled portion
        g.setColour(Palette::blueDim());
        g.fillRoundedRectangle((float)x, trackY - 1.5f, filled, 3.0f, 1.5f);

        // Thumb
        g.setColour(Palette::blue());
        g.fillEllipse(sliderPos - 4.0f, trackY - 4.0f, 8.0f, 8.0f);
    }

    int getSliderThumbRadius(juce::Slider&) override { return 4; }
};
