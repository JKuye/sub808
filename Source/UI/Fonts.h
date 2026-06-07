#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"

class Fonts
{
public:
    static Fonts& getInstance()
    {
        static Fonts inst;
        return inst;
    }

    juce::Font orbitron(float size, int style = juce::Font::plain)
    {
        if (orbitronTypeface == nullptr)
            orbitronTypeface = juce::Typeface::createSystemTypefaceFor(
                BinaryData::OrbitronRegular_ttf,
                BinaryData::OrbitronRegular_ttfSize);
        return juce::Font(orbitronTypeface).withHeight(size).withStyle(style);
    }

    juce::Font orbitronBold(float size)
    {
        if (orbitronBoldTypeface == nullptr)
            orbitronBoldTypeface = juce::Typeface::createSystemTypefaceFor(
                BinaryData::OrbitronBold_ttf,
                BinaryData::OrbitronBold_ttfSize);
        return juce::Font(orbitronBoldTypeface).withHeight(size);
    }

    juce::Font orbitronBlack(float size)
    {
        if (orbitronBlackTypeface == nullptr)
            orbitronBlackTypeface = juce::Typeface::createSystemTypefaceFor(
                BinaryData::OrbitronBlack_ttf,
                BinaryData::OrbitronBlack_ttfSize);
        return juce::Font(orbitronBlackTypeface).withHeight(size);
    }

private:
    Fonts() = default;
    juce::Typeface::Ptr orbitronTypeface;
    juce::Typeface::Ptr orbitronBoldTypeface;
    juce::Typeface::Ptr orbitronBlackTypeface;
};
