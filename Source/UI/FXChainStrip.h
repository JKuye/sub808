#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "CustomKnob.h"
#include "Sub808LookAndFeel.h"

struct FXSlotView : public juce::Component
{
    juce::String unitID;
    juce::String unitName;
    juce::String param1Label, param2Label;

    juce::TextButton bypassLed { "" };
    CustomKnob knob1, knob2;
    juce::Slider  wetSlider;
    juce::Label   wetLabel;

    bool isDropTarget = false;

    FXSlotView(const juce::String& id, const juce::String& name,
               const juce::String& p1, const juce::String& p2)
        : unitID(id), unitName(name), param1Label(p1), param2Label(p2),
          knob1(Palette::blue()), knob2(Palette::blue())
    {
        bypassLed.setClickingTogglesState(true);
        bypassLed.setToggleState(true, juce::dontSendNotification);
        bypassLed.setLookAndFeel(&lnf);
        addAndMakeVisible(bypassLed);
        addAndMakeVisible(knob1);
        addAndMakeVisible(knob2);

        wetSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        wetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        wetSlider.setRange(0.0, 1.0);
        wetSlider.setValue(0.5);
        wetSlider.setLookAndFeel(&lnf);
        addAndMakeVisible(wetSlider);

        wetLabel.setText("WET", juce::dontSendNotification);
        wetLabel.setFont(Fonts::getInstance().orbitron(5.5f));
        wetLabel.setColour(juce::Label::textColourId, Palette::textDim());
        addAndMakeVisible(wetLabel);
    }

    ~FXSlotView() override
    {
        bypassLed.setLookAndFeel(nullptr);
        wetSlider.setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        bool active = bypassLed.getToggleState();

        // Background
        g.setColour(isDropTarget ? Palette::borderHi().withAlpha(0.3f) : Palette::panel());
        g.fillRoundedRectangle(b.reduced(0.5f), 2.0f);

        // Border
        g.setColour(isDropTarget ? Palette::blue() : Palette::border());
        g.drawRoundedRectangle(b.reduced(0.5f), 2.0f, 1.0f);

        // Top edge gradient accent
        juce::ColourGradient topGrad(Palette::blueDim().withAlpha(0.0f), 0.f, b.getY(),
                                      Palette::blueDim(), b.getCentreX(), b.getY(), false);
        topGrad.addColour(1.0, Palette::blueDim().withAlpha(0.0f));
        g.setGradientFill(topGrad);
        g.fillRect(b.getX(), b.getY(), b.getWidth(), 1.0f);

        // Unit name
        g.setFont(Fonts::getInstance().orbitronBold(6.5f));
        g.setColour(active ? Palette::textHi() : Palette::textDim());
        g.drawText(unitName.toUpperCase(), 5, 3, getWidth() - 20, 12,
                   juce::Justification::centredLeft);

        // LED dot
        g.setColour(active ? Palette::blue() : Palette::borderHi());
        g.fillEllipse((float)getWidth() - 11.0f, 5.0f, 6.0f, 6.0f);
        if (active)
        {
            g.setColour(Palette::blue().withAlpha(0.3f));
            g.fillEllipse((float)getWidth() - 13.0f, 3.0f, 10.0f, 10.0f);
        }

        // Param labels under knobs
        g.setFont(Fonts::getInstance().orbitron(5.5f));
        g.setColour(Palette::textDim());
        auto kb1 = knob1.getBounds();
        auto kb2 = knob2.getBounds();
        g.drawText(param1Label, kb1.getX() - 2, kb1.getBottom() + 1,
                   kb1.getWidth() + 4, 9, juce::Justification::centred);
        g.drawText(param2Label, kb2.getX() - 2, kb2.getBottom() + 1,
                   kb2.getWidth() + 4, 9, juce::Justification::centred);

        // WET label
        g.setColour(Palette::textDim());
        g.setFont(Fonts::getInstance().orbitron(5.5f));
        g.drawText("WET", 4, getHeight() - 14, 22, 10, juce::Justification::centredLeft);
    }

    void resized() override
    {
        int w = getWidth(), h = getHeight();
        bypassLed.setBounds(w - 14, 2, 12, 14);

        // Two knobs side by side, centred in the slot
        int kw = 24, kh = 24;
        int kx1 = (w / 2) - kw - 2;
        int kx2 = (w / 2) + 2;
        int ky  = 17;
        knob1.setBounds(kx1, ky, kw, kh);
        knob2.setBounds(kx2, ky, kw, kh);

        wetLabel.setBounds(4, h - 14, 20, 10);
        wetSlider.setBounds(24, h - 13, w - 28, 9);
    }

private:
    Sub808LookAndFeel lnf;
};

//==============================================================================
class FXChainStrip : public juce::Component
{
public:
    std::vector<std::unique_ptr<FXSlotView>> slots;
    std::function<void(int,int)> onReorder;

    FXChainStrip()
    {
        // id, display name, param1 label, param2 label — per spec
        struct SlotDef { const char* id; const char* name; const char* p1; const char* p2; };
        static const SlotDef defs[] = {
            { "mseq",     "MS EQ",    "Lo Wid", "Hi Wid" },
            { "chorus",   "Chorus",   "Rate",   "Depth"  },
            { "haas",     "Haas",     "Delay",  "Pan"    },
            { "transient","Transient","Attack",  "Sustain"},
            { "comp",     "Comp",     "Thresh", "Ratio"  },
            { "crusher",  "Crush",    "Bits",   "Rate"   },
            { "ringmod",  "Ring Mod", "Freq",   "Track"  },
            { "tremolo",  "Tremolo",  "Rate",   "Depth"  },
            { "limiter",  "Limiter",  "Ceil",   "Rel"    },
        };

        for (auto& d : defs)
        {
            auto s = std::make_unique<FXSlotView>(d.id, d.name, d.p1, d.p2);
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

        // Header
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::blueDim());
        g.drawText("//", 10, 3, 18, 12, juce::Justification::centredLeft);
        g.setColour(Palette::textDim());
        g.drawText("FX CHAIN", 26, 3, 80, 12, juce::Justification::centredLeft);

        // Arrow separators between slots
        g.setFont(Fonts::getInstance().orbitron(8.0f));
        g.setColour(Palette::blueDim());
        for (int i = 0; i + 1 < (int)slots.size(); ++i)
        {
            int arrowX = slots[i]->getBounds().getRight();
            g.drawText(">", arrowX - 1, getHeight() / 2 - 8, 8, 16,
                       juce::Justification::centred);
        }
    }

    void resized() override
    {
        int headerH = 18;
        auto area = getLocalBounds().reduced(6).withTrimmedTop(headerH);
        int n = (int)slots.size();
        int slotW = (area.getWidth() + 4) / n;
        for (int i = 0; i < n; ++i)
            slots[i]->setBounds(area.getX() + i * slotW, area.getY(),
                                 slotW - 4, area.getHeight());
    }
};
