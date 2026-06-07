#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"

class BottomBar : public juce::Component
{
public:
    BottomBar()
    {
        vuLevels.fill(0.0f);
    }

    void setStatus(double sampleRate, int bufferSize, float cpuPercent)
    {
        status = juce::String("Ready  \xC2\xB7  ") +
                 juce::String(sampleRate / 1000.0, 1) + "kHz  \xC2\xB7  " +
                 juce::String(bufferSize) + " smp  \xC2\xB7  CPU " +
                 juce::String(cpuPercent, 1) + "%";
        repaint();
    }

    void setVULevel(float normLevel)
    {
        // Shift right, insert new value on left
        for (int i = (int)vuLevels.size()-1; i > 0; --i)
            vuLevels[i] = vuLevels[i-1] * 0.85f;
        vuLevels[0] = normLevel;
        repaint();
    }

    void setPresetName(const juce::String& name)
    {
        presetName = name;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::panel());
        g.fillRect(getLocalBounds());
        g.setColour(Palette::border());
        g.drawHorizontalLine(0, 0.0f, (float)getWidth());

        // Status string
        g.setFont(Fonts::getInstance().orbitron(7.0f));
        g.setColour(Palette::textDim());
        g.drawText(status, 10, 0, 300, getHeight(), juce::Justification::centredLeft);

        // VU meters (14 bars, 3px wide, 2px gap)
        int totalW = 14 * (3 + 2) - 2;
        int startX = (getWidth() - totalW) / 2;
        for (int i = 0; i < 14; ++i)
        {
            float level = vuLevels[i % (int)vuLevels.size()];
            int barH = (int)(level * (getHeight() - 6));
            juce::Colour c = (level < 0.7f) ? Palette::blue() :
                              (level < 0.9f) ? Palette::cyan() : Palette::red();
            g.setColour(c);
            g.fillRect(startX + i*(3+2), getHeight()/2 - barH/2, 3, barH);
        }

        // Preset name
        g.setFont(Fonts::getInstance().orbitron(7.0f));
        g.setColour(Palette::textDim());
        g.drawText("Preset:", getWidth()-180, 0, 50, getHeight(), juce::Justification::centredLeft);
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::blue());
        g.drawText(presetName, getWidth()-130, 0, 120, getHeight(), juce::Justification::centredLeft);
    }

    void resized() override {}

private:
    juce::String status = "Ready";
    juce::String presetName = "Default";
    std::array<float, 14> vuLevels;
};
