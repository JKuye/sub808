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
        auto b = getLocalBounds().toFloat();

        // Background
        g.fillAll(Palette::bg());

        // Scanlines: repeating horizontal lines every 4px
        g.setColour(juce::Colour(0x0364b4ff)); // scanlines ~rgba(100,180,255,0.012)
        for (float y = 0.0f; y < b.getHeight(); y += 4.0f)
            g.drawHorizontalLine((int)y, 0.0f, b.getWidth());

        // Corner accents (12×12px brackets)
        drawCorner(g, 0.0f, 0.0f, false, false);
        drawCorner(g, b.getWidth() - 12.0f, 0.0f, true, false);
        drawCorner(g, 0.0f, b.getHeight() - 12.0f, false, true);
        drawCorner(g, b.getWidth() - 12.0f, b.getHeight() - 12.0f, true, true);
    }

private:
    void drawCorner(juce::Graphics& g, float x, float y, bool flipX, bool flipY)
    {
        g.setColour(Palette::blue());
        float sx = flipX ? -1.0f : 1.0f;
        float sy = flipY ? -1.0f : 1.0f;
        // Horizontal line
        g.fillRect(x, y, sx * 12.0f, 1.0f);
        // Vertical line
        g.fillRect(x, y, 1.0f, sy * 12.0f);
    }
};
