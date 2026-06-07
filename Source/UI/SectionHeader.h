#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"

// Standard section header: "// LABEL ─────────────"
class SectionHeader : public juce::Component
{
public:
    explicit SectionHeader(const juce::String& label) : label(label) {}

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));

        // Prefix "//" in blue-dim
        g.setColour(Palette::blueDim());
        g.drawText("// ", b.removeFromLeft(20), juce::Justification::centredLeft);

        // Label in text-dim
        g.setColour(Palette::textDim());
        auto textBounds = b.removeFromLeft(getStringWidth());
        g.drawText(label.toUpperCase(), textBounds, juce::Justification::centredLeft);

        // Horizontal rule
        int ruleY = b.getCentreY();
        g.setColour(Palette::border());
        g.drawHorizontalLine(ruleY, (float)b.getX() + 4.0f, (float)getWidth());
    }

    void resized() override {}

private:
    int getStringWidth()
    {
        return (int)(Fonts::getInstance().orbitronBold(7.0f)
            .getStringWidth(label.toUpperCase()) + 4);
    }
    juce::String label;
};
