#pragma once
#include <JuceHeader.h>
#include "Palette.h"

// Draws the plugin background: bg fill, scanline overlay, corner accents
class ShellComponent : public juce::Component
{
public:
    ShellComponent() { setInterceptsMouseClicks(false, false); }

    void paint(juce::Graphics& g) override
    {
        // Background fill only — scanlines and corner accents are drawn
        // by ScanlineOverlay which sits on top of all panels
        g.fillAll(Palette::bg());
    }
};
