#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "CustomKnob.h"

struct FXSlotView : public juce::Component
{
    juce::String unitID;
    juce::String unitName;
    juce::TextButton bypassLed { "" };
    CustomKnob knob1 { Palette::blue() };
    CustomKnob knob2 { Palette::blue() };
    juce::Slider wetSlider;
    juce::Label wetLabel;

    bool isDragging = false;
    bool isDropTarget = false;

    FXSlotView(const juce::String& id, const juce::String& name)
        : unitID(id), unitName(name)
    {
        bypassLed.setClickingTogglesState(true);
        bypassLed.setToggleState(true, juce::dontSendNotification); // active by default
        addAndMakeVisible(bypassLed);
        addAndMakeVisible(knob1);
        addAndMakeVisible(knob2);

        wetSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        wetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        wetSlider.setRange(0.0, 1.0);
        wetSlider.setValue(0.5);
        addAndMakeVisible(wetSlider);

        wetLabel.setText("WET", juce::dontSendNotification);
        wetLabel.setFont(Fonts::getInstance().orbitron(6.0f));
        wetLabel.setColour(juce::Label::textColourId, Palette::textDim());
        addAndMakeVisible(wetLabel);
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        g.setColour(isDropTarget ? Palette::borderHi() : Palette::border());
        g.drawRect(b, 1.0f);
        g.setColour(Palette::panel());
        g.fillRect(b.reduced(1.0f));

        // Top edge gradient
        juce::ColourGradient topGrad(juce::Colours::transparentBlack, 0.f, 0.f,
                                      Palette::blueDim(), (float)getWidth()*0.5f, 0.f, false);
        topGrad.addColour(1.0, juce::Colours::transparentBlack);
        g.setGradientFill(topGrad);
        g.fillRect(0.0f, 0.0f, b.getWidth(), 1.0f);

        // Unit name
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::textHi());
        g.drawText(unitName.toUpperCase(), 4, 3, getWidth()-24, 12, juce::Justification::centredLeft);

        // LED indicator circle
        bool active = bypassLed.getToggleState();
        g.setColour(active ? Palette::blue() : Palette::borderHi());
        g.fillEllipse((float)getWidth()-13.0f, 4.0f, 6.0f, 6.0f);
        if (active) {
            g.setColour(Palette::blue().withAlpha(0.3f));
            g.fillEllipse((float)getWidth()-15.0f, 2.0f, 10.0f, 10.0f);
        }
    }

    void resized() override
    {
        bypassLed.setBounds(getWidth()-16, 2, 14, 14);
        knob1.setBounds(4,  18, 24, 24);
        knob2.setBounds(32, 18, 24, 24);
        wetLabel.setBounds(4, getHeight()-16, 16, 10);
        wetSlider.setBounds(20, getHeight()-14, getWidth()-24, 10);
    }
};

//==============================================================================
class FXChainStrip : public juce::Component
{
public:
    std::vector<std::unique_ptr<FXSlotView>> slots;

    std::function<void(int,int)> onReorder; // fromIndex, toIndex

    FXChainStrip()
    {
        const char* ids[]   = { "mseq",   "chorus", "haas",  "transient",
                                  "comp",   "crusher","ringmod","tremolo", "limiter" };
        const char* names[] = { "MS EQ",  "Chorus", "Haas",  "Transient",
                                  "Comp",   "Crush",  "Ring",  "Tremolo",  "Limiter" };

        for (int i = 0; i < 9; ++i) {
            auto s = std::make_unique<FXSlotView>(ids[i], names[i]);
            addAndMakeVisible(*s);
            slots.push_back(std::move(s));
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::panel());
        g.fillRect(getLocalBounds());
        g.setColour(Palette::border());
        g.drawRect(getLocalBounds().toFloat(), 1.0f);

        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::textDim());
        g.drawText("// FX CHAIN", 10, 2, 100, 12, juce::Justification::centredLeft);

        // Arrow separators
        g.setColour(Palette::blueDim());
        for (int i = 0; i < (int)slots.size() - 1; ++i)
        {
            auto right = slots[i]->getBounds().getRight();
            g.setFont(Fonts::getInstance().orbitron(9.0f));
            g.drawText("\xE2\x80\xBA", right, getHeight()/2 - 8, 10, 16, juce::Justification::centred);
        }
    }

    void resized() override
    {
        int headerH = 16;
        auto area = getLocalBounds().reduced(8).withTrimmedTop(headerH);
        int slotW = area.getWidth() / (int)slots.size();
        for (int i = 0; i < (int)slots.size(); ++i)
            slots[i]->setBounds(area.getX() + i*slotW, area.getY(), slotW - 2, area.getHeight());
    }
};
