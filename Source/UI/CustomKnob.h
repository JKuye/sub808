#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"

// Custom arc-style knob matching the spec's design
class CustomKnob : public juce::Slider
{
public:
    explicit CustomKnob(juce::Colour accentColour = Palette::blue())
        : accent(accentColour)
    {
        setSliderStyle(juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    }

    void paint(juce::Graphics& g) override;

    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    juce::Colour accent;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CustomKnob)
};
