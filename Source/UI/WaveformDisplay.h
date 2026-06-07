#pragma once
#include <JuceHeader.h>
#include "Palette.h"

class WaveformDisplay : public juce::Component, private juce::Timer
{
public:
    WaveformDisplay()
    {
        startTimerHz(30);
    }

    void setSampleBuffer(const juce::AudioBuffer<float>* buf)
    {
        sampleBuffer = buf;
        buildWaveformPath();
    }

    void setPlaybackPosition(float normPos)
    {
        if (std::fabs(normPos - playbackPos) > 0.002f) {
            playbackPos = normPos;
            repaint();
        }
    }

    void setTrimHandles(float start, float end)
    {
        trimStart = start;
        trimEnd   = end;
        repaint();
    }

    std::function<void(float,float)> onTrimChanged;

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        g.setColour(juce::Colour(0xff040c16));
        g.fillRect(b);
        g.setColour(Palette::border());
        g.drawRect(b, 1.0f);

        if (sampleBuffer && sampleBuffer->getNumSamples() > 0)
        {
            // Fill
            juce::Path fill = waveformPath;
            fill.lineTo(b.getRight(), b.getBottom());
            fill.lineTo(b.getX(), b.getBottom());
            fill.closeSubPath();
            g.setColour(Palette::blue().withAlpha(0.05f));
            g.fillPath(fill);

            // Glow pass
            g.setColour(Palette::blue().withAlpha(0.12f));
            g.strokePath(waveformPath, juce::PathStrokeType(4.0f));

            // Main stroke
            g.setColour(Palette::blue().withAlpha(0.55f));
            g.strokePath(waveformPath, juce::PathStrokeType(1.0f));
        }
        else
        {
            // Placeholder: decaying sine
            drawPlaceholder(g);
        }

        // Trim handles
        float startX = b.getX() + trimStart * b.getWidth();
        float endX   = b.getX() + trimEnd   * b.getWidth();
        g.setColour(Palette::cyan());
        g.drawVerticalLine((int)startX, b.getY(), b.getBottom());
        g.drawVerticalLine((int)endX,   b.getY(), b.getBottom());

        // Playback head
        float phX = b.getX() + playbackPos * b.getWidth();
        g.setColour(Palette::blue());
        g.drawVerticalLine((int)phX, b.getY(), b.getBottom());
    }

    void resized() override { buildWaveformPath(); }

private:
    void timerCallback() override { /* position updated externally */ }

    void buildWaveformPath()
    {
        waveformPath.clear();
        if (!sampleBuffer || sampleBuffer->getNumSamples() == 0) return;

        auto b = getLocalBounds().toFloat();
        int w = (int)b.getWidth();
        if (w <= 0) return;

        const float* data = sampleBuffer->getReadPointer(0);
        int N = sampleBuffer->getNumSamples();
        float midY = b.getCentreY();
        float scale = b.getHeight() * 0.45f;

        waveformPath.startNewSubPath(b.getX(), midY);
        for (int x = 0; x < w; ++x)
        {
            int idx = (int)((float)x / (float)(w-1) * (float)(N-1));
            idx = juce::jlimit(0, N-1, idx);
            float y = midY - data[idx] * scale;
            waveformPath.lineTo(b.getX() + (float)x, y);
        }
    }

    void drawPlaceholder(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        float midY = b.getCentreY();
        float decay = 0.9f;
        float amp = b.getHeight() * 0.4f;

        juce::Path p;
        p.startNewSubPath(b.getX(), midY);
        for (float x = 0; x < b.getWidth(); x += 1.0f)
        {
            float t = x / b.getWidth();
            float env = amp * std::pow(decay, t * 50.0f);
            float y = midY + env * std::sin(t * 8.0f * juce::MathConstants<float>::twoPi);
            x == 0 ? p.startNewSubPath(b.getX() + x, y) : p.lineTo(b.getX() + x, y);
        }
        g.setColour(Palette::blue().withAlpha(0.3f));
        g.strokePath(p, juce::PathStrokeType(1.0f));
    }

    const juce::AudioBuffer<float>* sampleBuffer = nullptr;
    juce::Path waveformPath;
    float playbackPos = 0.0f;
    float trimStart   = 0.0f;
    float trimEnd     = 1.0f;
};
