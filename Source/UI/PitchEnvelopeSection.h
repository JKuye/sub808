#pragma once
#include <JuceHeader.h>
#include "Palette.h"
#include "Fonts.h"
#include "SectionHeader.h"
#include "CustomKnob.h"

class CurveEditor : public juce::Component
{
public:
    std::function<void(float,float,float)> onCurveChanged;

    void setCurveParams(float depth, float timeMs, float curve)
    {
        pitchDepth = depth; pitchTime = timeMs; pitchCurve = curve;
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
        g.setColour(Palette::border().withAlpha(0.5f));
        g.drawHorizontalLine((int)b.getCentreY(), b.getX(), b.getRight());
        for (int i = 1; i <= 3; ++i)
            g.drawVerticalLine((int)(b.getX() + b.getWidth() * i / 4.0f), b.getY(), b.getBottom());

        // Curve path
        juce::Path path;
        for (int px = 0; px < (int)b.getWidth(); ++px)
        {
            float t = (float)px / (b.getWidth() - 1.0f);
            float env = evaluateEnv(t, pitchCurve);
            float pitchNorm = env; // 1.0 at start, 0.0 at end
            float y = b.getBottom() - pitchNorm * b.getHeight();
            if (px == 0) path.startNewSubPath(b.getX(), y);
            else         path.lineTo(b.getX() + (float)px, y);
        }

        // Glow
        g.setColour(Palette::blue().withAlpha(0.25f));
        g.strokePath(path, juce::PathStrokeType(4.0f));

        // Fill
        juce::Path fill = path;
        fill.lineTo(b.getRight(), b.getBottom());
        fill.lineTo(b.getX(), b.getBottom());
        fill.closeSubPath();
        g.setColour(Palette::blue().withAlpha(0.06f));
        g.fillPath(fill);

        // Main curve
        g.setColour(Palette::blue());
        g.strokePath(path, juce::PathStrokeType(1.5f));

        // Axis labels
        g.setFont(Fonts::getInstance().orbitron(7.0f));
        g.setColour(Palette::borderHi());
        g.drawText("0", b.removeFromLeft(10).removeFromTop(10), juce::Justification::centred);
        g.drawText("2000ms", getLocalBounds().toFloat().removeFromRight(40).removeFromTop(10),
                   juce::Justification::centred);
    }

private:
    float evaluateEnv(float u, float curve) const
    {
        u = juce::jlimit(0.0f, 1.0f, u);
        auto logC = [](float x) {
            constexpr float k = 9.0f;
            return 1.0f - std::log(1.0f + k*x) / std::log(1.0f + k);
        };
        auto linC = [](float x) { return 1.0f - x; };
        auto expC = [](float x) {
            constexpr float k = 5.0f;
            float r = std::exp(-k*x);
            float n = (r - std::exp(-k)) / (1.0f - std::exp(-k));
            return juce::jlimit(0.0f, 1.0f, n);
        };
        if (curve <= 0.5f) {
            float t = curve / 0.5f;
            return logC(u) * (1.0f-t) + linC(u) * t;
        } else {
            float t = (curve - 0.5f) / 0.5f;
            return linC(u) * (1.0f-t) + expC(u) * t;
        }
    }

    float pitchDepth = -24.0f;
    float pitchTime  = 480.0f;
    float pitchCurve = 0.4f;
};

//==============================================================================
class PitchEnvelopeSection : public juce::Component
{
public:
    CurveEditor curveEditor;

    // Knobs: Depth, Time, Curve, VelDepth, Glide, Shimmer, Fine, Lock
    CustomKnob knobDepth  { Palette::blue() };
    CustomKnob knobTime   { Palette::blue() };
    CustomKnob knobCurve  { Palette::blue() };
    CustomKnob knobVel    { Palette::blue() };
    CustomKnob knobGlide  { Palette::green() };
    CustomKnob knobShimmer{ Palette::blue() };
    CustomKnob knobFine   { Palette::blue() };
    CustomKnob knobLock   { Palette::cyan() };

    juce::TextButton bypassButton { "Active" };

    PitchEnvelopeSection()
    {
        addAndMakeVisible(curveEditor);
        addAndMakeVisible(knobDepth);
        addAndMakeVisible(knobTime);
        addAndMakeVisible(knobCurve);
        addAndMakeVisible(knobVel);
        addAndMakeVisible(knobGlide);
        addAndMakeVisible(knobShimmer);
        addAndMakeVisible(knobFine);
        addAndMakeVisible(knobLock);
        addAndMakeVisible(bypassButton);
        bypassButton.setClickingTogglesState(true);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(Palette::border());
        g.drawHorizontalLine(getHeight() - 1, 0.0f, (float)getWidth());

        // Section label
        g.setFont(Fonts::getInstance().orbitronBold(7.0f));
        g.setColour(Palette::textDim());
        g.drawText("// PITCH ENVELOPE", 10, 4, 200, 14, juce::Justification::centredLeft);

        // Knob labels
        const char* labels[] = { "Depth", "Time", "Curve", "Vel->D",
                                   "Glide", "Shimmer", "Fine", "Lock" };
        auto* knobs = getKnobArray();
        for (int i = 0; i < 8; ++i)
        {
            auto kb = knobs[i]->getBounds().toFloat();
            g.setFont(Fonts::getInstance().orbitron(6.0f));
            g.setColour(Palette::textDim());
            g.drawText(labels[i], (int)kb.getX() - 2, (int)kb.getBottom() + 1,
                       (int)kb.getWidth() + 4, 10, juce::Justification::centred);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(8);
        area.removeFromTop(20); // header space

        bypassButton.setBounds(area.removeFromTop(0).withWidth(0)); // will position in header
        bypassButton.setBounds(getWidth() - 80, 4, 72, 16);

        curveEditor.setBounds(area.removeFromTop(108).removeFromLeft(185));
        area.removeFromTop(8);

        // Knob grid 4×2
        auto* knobs = getKnobArray();
        int kw = 40, kh = 40;
        int cols = 4;
        for (int i = 0; i < 8; ++i)
        {
            int col = i % cols;
            int row = i / cols;
            knobs[i]->setBounds(8 + col * (kw + 8), 136 + row * (kh + 18), kw, kh);
        }
    }

private:
    juce::Component* getKnobArray_impl[8];
    juce::Component** getKnobArray()
    {
        getKnobArray_impl[0] = &knobDepth;
        getKnobArray_impl[1] = &knobTime;
        getKnobArray_impl[2] = &knobCurve;
        getKnobArray_impl[3] = &knobVel;
        getKnobArray_impl[4] = &knobGlide;
        getKnobArray_impl[5] = &knobShimmer;
        getKnobArray_impl[6] = &knobFine;
        getKnobArray_impl[7] = &knobLock;
        return (juce::Component**)getKnobArray_impl;
    }
};
