#include "CustomKnob.h"
#include <cmath>

static constexpr float kStartAngle = juce::MathConstants<float>::pi * 1.25f; // -135°
static constexpr float kEndAngle   = juce::MathConstants<float>::pi * 2.75f; // +135°

void CustomKnob::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    float cx = bounds.getCentreX();
    float cy = bounds.getCentreY();
    float r  = bounds.getWidth() * 0.5f;

    // Body: radial gradient #0e1c2e centre → #040c16 edge
    {
        juce::ColourGradient grad(Palette::panel2(), cx, cy,
                                   juce::Colour(0xff040c16), cx, cy + r, true);
        g.setGradientFill(grad);
        g.fillEllipse(bounds);
    }

    // Border
    g.setColour(Palette::border());
    g.drawEllipse(bounds, 1.5f);

    // Inner ring
    auto innerBounds = bounds.reduced(5.0f);
    g.setColour(Palette::panel().withAlpha(0.5f));
    g.drawEllipse(innerBounds, 0.5f);

    // Compute angle from normalised value
    double normVal = (getValue() - getMinimum()) / (getMaximum() - getMinimum());
    float angle = kStartAngle + (float)normVal * (kEndAngle - kStartAngle);

    // Glow arc (wide, translucent)
    {
        juce::Path arc;
        arc.addCentredArc(cx, cy, r - 3.0f, r - 3.0f, 0.0f,
                           kStartAngle, angle, true);
        g.setColour(accent.withAlpha(0.1f));
        g.strokePath(arc, juce::PathStrokeType(5.0f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Main arc
    {
        juce::Path arc;
        arc.addCentredArc(cx, cy, r - 3.0f, r - 3.0f, 0.0f,
                           kStartAngle, angle, true);
        g.setColour(accent);
        g.strokePath(arc, juce::PathStrokeType(2.0f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Indicator line from centre to arc end
    float indX = cx + (r - 3.0f) * std::cos(angle - juce::MathConstants<float>::halfPi);
    float indY = cy + (r - 3.0f) * std::sin(angle - juce::MathConstants<float>::halfPi);
    g.setColour(accent.withAlpha(0.5f));
    g.drawLine(cx, cy, indX, indY, 1.5f);

    // Indicator dot
    g.setColour(accent);
    g.fillEllipse(indX - 2.5f, indY - 2.5f, 5.0f, 5.0f);
    // Dot glow
    g.setColour(accent.withAlpha(0.3f));
    g.fillEllipse(indX - 4.0f, indY - 4.0f, 8.0f, 8.0f);
}

void CustomKnob::mouseDoubleClick(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    // Show value input dialog
    auto* editor = new juce::AlertWindow("Set Value", "Enter value:", juce::MessageBoxIconType::NoIcon);
    editor->addTextEditor("val", juce::String(getValue(), 3));
    editor->addButton("OK",     1, juce::KeyPress(juce::KeyPress::returnKey));
    editor->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    editor->enterModalState(true, juce::ModalCallbackFunction::create(
        [this, editor](int result) {
            if (result == 1)
            {
                double v = editor->getTextEditorContents("val").getDoubleValue();
                setValue(juce::jlimit(getMinimum(), getMaximum(), v),
                         juce::sendNotificationAsync);
            }
        }));
}
