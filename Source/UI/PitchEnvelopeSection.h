#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "CustomKnob.h"
#include "Sub808LookAndFeel.h"
#include <cmath>

//==============================================================================
class CurveEditor : public juce::Component
{
public:
    void setCurveParams(float /*depth*/, float /*timeMs*/, float curve)
    {
        pitchCurve = curve;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        g.setColour(juce::Colour(0xff040c16));
        g.fillRect(b);
        g.setColour(Palette::border());
        g.drawRect(b, 1.0f);

        // Grid
        g.setColour(Palette::border());
        g.drawHorizontalLine((int)b.getCentreY(), b.getX(), b.getRight());
        for (int i = 1; i <= 3; ++i)
            g.drawVerticalLine((int)(b.getX() + b.getWidth() * i / 4.0f), b.getY(), b.getBottom());

        // Curve path
        juce::Path path;
        for (int px = 0; px < (int)b.getWidth(); ++px)
        {
            float t = (float)px / (b.getWidth() - 1.0f);
            float env = evaluateEnv(t, pitchCurve);
            float y = b.getBottom() - env * (b.getHeight() - 4.0f) - 2.0f;
            if (px == 0) path.startNewSubPath(b.getX(), y);
            else         path.lineTo(b.getX() + (float)px, y);
        }

        // Glow then fill
        g.setColour(Palette::blue().withAlpha(0.25f));
        g.strokePath(path, juce::PathStrokeType(4.0f));

        juce::Path fill = path;
        fill.lineTo(b.getRight(), b.getBottom());
        fill.lineTo(b.getX(), b.getBottom());
        fill.closeSubPath();
        g.setColour(Palette::blue().withAlpha(0.06f));
        g.fillPath(fill);

        g.setColour(Palette::blue());
        g.strokePath(path, juce::PathStrokeType(1.5f));

        // Axis labels
        g.setFont(Fonts::getInstance().orbitron(7.0f));
        g.setColour(Palette::borderHi());
        g.drawText("0", (int)b.getX() + 2, (int)b.getY() + 2, 20, 10,
                   juce::Justification::centredLeft);
        g.drawText("2000ms", (int)b.getRight() - 46, (int)b.getY() + 2, 44, 10,
                   juce::Justification::centredRight);
    }

private:
    float evaluateEnv(float u, float curve) const
    {
        u = juce::jlimit(0.0f, 1.0f, u);
        auto logC = [](float x) {
            const float k = 9.0f;
            return 1.0f - std::log(1.0f + k*x) / std::log(1.0f + k);
        };
        auto linC = [](float x) { return 1.0f - x; };
        auto expC = [](float x) {
            const float k = 5.0f;
            float r = std::exp(-k*x);
            float n = (r - std::exp(-k)) / (1.0f - std::exp(-k));
            return juce::jlimit(0.0f, 1.0f, n);
        };
        if (curve <= 0.5f) {
            float t = curve / 0.5f;
            return logC(u) * (1.0f-t) + linC(u) * t;
        }
        float t = (curve - 0.5f) / 0.5f;
        return linC(u) * (1.0f-t) + expC(u) * t;
    }

    float pitchCurve = 0.4f;
};

//==============================================================================
class PitchEnvelopeSection : public juce::Component
{
public:
    CurveEditor curveEditor;

    CustomKnob knobDepth  { Palette::blue()  };
    CustomKnob knobTime   { Palette::blue()  };
    CustomKnob knobCurve  { Palette::blue()  };
    CustomKnob knobVel    { Palette::blue()  };
    CustomKnob knobGlide  { Palette::green() };
    CustomKnob knobShimmer{ Palette::blue()  };
    CustomKnob knobFine   { Palette::blue()  };
    CustomKnob knobLock   { Palette::cyan()  };

    juce::TextButton bypassButton { "Active" };

    PitchEnvelopeSection()
    {
        addAndMakeVisible(curveEditor);

        CustomKnob* knobs[] = { &knobDepth, &knobTime, &knobCurve, &knobVel,
                                 &knobGlide, &knobShimmer, &knobFine, &knobLock };
        for (auto* k : knobs) addAndMakeVisible(k);

        bypassButton.setClickingTogglesState(true);
        bypassButton.setLookAndFeel(&lnf);
        addAndMakeVisible(bypassButton);

        bypassButton.onClick = [this] { updateBypassState(); };
    }

    ~PitchEnvelopeSection() override
    {
        bypassButton.setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::panel2());
        g.fillRect(getLocalBounds());
        g.setColour(Palette::border());
        g.drawRect(getLocalBounds().toFloat(), 1.0f);

        // Section header
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::blueDim());
        g.drawText("//", 10, 5, 18, 12, juce::Justification::centredLeft);
        g.setColour(Palette::textDim());
        g.drawText("PITCH ENVELOPE", 26, 5, 160, 12, juce::Justification::centredLeft);
        g.setColour(Palette::border());
        g.drawHorizontalLine(18, 170.0f, (float)getWidth() - 90.0f);

        // Knob labels
        const char* kLabels[] = { "Depth", "Time", "Curve", "Vel->D",
                                   "Glide", "Shimmer", "Fine", "Lock" };
        CustomKnob* knobs[] = { &knobDepth, &knobTime, &knobCurve, &knobVel,
                                 &knobGlide, &knobShimmer, &knobFine, &knobLock };
        g.setFont(Fonts::getInstance().orbitron(6.0f));
        for (int i = 0; i < 8; ++i)
        {
            auto kb = knobs[i]->getBounds();
            g.setColour(Palette::textDim());
            g.drawText(kLabels[i],
                       kb.getX() - 4, kb.getBottom() + 2,
                       kb.getWidth() + 8, 10,
                       juce::Justification::centred);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        area.removeFromTop(22); // header

        // Bypass button — top right
        bypassButton.setBounds(getWidth() - 82, 4, 74, 16);

        // Curve editor: left 40% of content area, full height
        int curveW = (int)(area.getWidth() * 0.40f);
        curveEditor.setBounds(area.removeFromLeft(curveW));

        area.removeFromLeft(12); // gap

        // Knob grid: 4 columns × 2 rows spread across remaining space
        int cols = 4;
        int kw = 40, kh = 40;
        int colSpacing = (area.getWidth() - cols * kw) / (cols - 1);
        int rowH = (area.getHeight() - 2 * kh - 14) / 2; // split into two rows with a gap

        CustomKnob* knobs[] = { &knobDepth, &knobTime, &knobCurve, &knobVel,
                                 &knobGlide, &knobShimmer, &knobFine, &knobLock };

        for (int i = 0; i < 8; ++i)
        {
            int col = i % cols;
            int row = i / cols;
            int x = area.getX() + col * (kw + colSpacing);
            int y = area.getY() + row * (kh + 18 + rowH / 2);
            knobs[i]->setBounds(x, y, kw, kh);
        }
    }

private:
    Sub808LookAndFeel lnf;

    void updateBypassState()
    {
        bool bypassed = bypassButton.getToggleState();
        bypassButton.setButtonText(bypassed ? "Bypassed" : "Active");

        float alpha = bypassed ? 0.3f : 1.0f;
        curveEditor.setAlpha(alpha);
        CustomKnob* knobs[] = { &knobDepth, &knobTime, &knobCurve, &knobVel,
                                 &knobGlide, &knobShimmer, &knobFine, &knobLock };
        for (auto* k : knobs) { k->setAlpha(alpha); k->setEnabled(!bypassed); }
        repaint();
    }
};
