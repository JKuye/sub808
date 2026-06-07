#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "Sub808LookAndFeel.h"

class HeaderComponent : public juce::Component, private juce::Timer
{
public:
    std::function<void(int)> onGenreSelected;

    HeaderComponent()
    {
        for (int i = 0; i < 3; ++i)
        {
            const char* labels[] = { "Trap", "Drill", "Jungle" };
            genreButtons[i].setButtonText(labels[i]);
            genreButtons[i].setClickingTogglesState(true);
            genreButtons[i].setRadioGroupId(1);
            genreButtons[i].setLookAndFeel(&lnf);
            genreButtons[i].onClick = [this, i] {
                if (onGenreSelected) onGenreSelected(i);
            };
            addAndMakeVisible(genreButtons[i]);
        }
        genreButtons[0].setToggleState(true, juce::dontSendNotification);
        startTimer(2000);
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        g.setColour(Palette::panel());
        g.fillRect(b);

        g.setColour(Palette::borderHi());
        g.drawHorizontalLine(getHeight() - 1, 0.0f, (float)getWidth());

        // Gradient bottom edge
        juce::ColourGradient grad(juce::Colours::transparentBlack, 0.0f, 0.0f,
                                   Palette::blue().withAlpha(0.4f), (float)getWidth()*0.5f, 0.0f, false);
        grad.addColour(1.0f, juce::Colours::transparentBlack);
        g.setGradientFill(grad);
        g.fillRect(0.0f, (float)getHeight() - 1.0f, (float)getWidth(), 1.0f);

        // Logo
        g.setFont(Fonts::getInstance().orbitronBlack(24.0f));
        g.setColour(Palette::blue());
        g.drawText("SUB\xC2\xB7" "808", 20, 8, 160, 28, juce::Justification::centredLeft);

        // Sub-label
        g.setFont(Fonts::getInstance().orbitron(8.0f));
        g.setColour(Palette::textDim());
        g.drawText("Bass Sampler v1.0  \xC2\xB7  Cryo Edition", 20, 34, 300, 12, juce::Justification::centredLeft);

        // Status LED
        g.setColour(Palette::green().withAlpha(ledAlpha));
        g.fillEllipse((float)getWidth() - 20.0f, 20.0f, 7.0f, 7.0f);
    }

    void resized() override
    {
        int btnY = 12, btnH = 26, btnW = 56;
        int startX = getWidth() - 3 * btnW - 40;
        for (int i = 0; i < 3; ++i)
            genreButtons[i].setBounds(startX + i * (btnW + 2), btnY, btnW, btnH);
    }

    ~HeaderComponent() override
    {
        for (auto& b : genreButtons)
            b.setLookAndFeel(nullptr);
    }

private:
    void timerCallback() override
    {
        // Pulse LED
        ledPhase += 0.1f;
        if (ledPhase > 1.0f) ledPhase -= 1.0f;
        ledAlpha = 0.4f + 0.6f * (std::sin(ledPhase * juce::MathConstants<float>::twoPi) * 0.5f + 0.5f);
        repaint();
    }

    Sub808LookAndFeel lnf;
    juce::TextButton genreButtons[3];
    float ledAlpha = 1.0f;
    float ledPhase = 0.0f;
};
