#include "SamplePlayer.h"
#include <cmath>

SamplePlayer::SamplePlayer()
{
    formatManager.registerBasicFormats();
}

void SamplePlayer::prepare(double sr, int /*blockSize*/,
                             juce::AudioProcessorValueTreeState& apvts)
{
    sampleRate = sr;
    apvts_ptr  = &apvts;
    pitchEnv.prepare(sr);
    playing    = false;
    readPosA   = 0.0;
    readPosB   = 0.0;
}

void SamplePlayer::noteOn(int midiNote, float velocity, bool isLegato)
{
    if (!apvts_ptr) return;

    currentNote     = midiNote;
    currentVelocity = velocity;

    float prevEnv = pitchEnv.getCurrentValue();
    float depth  = *apvts_ptr->getRawParameterValue("pitchDepth");
    float timeMs = *apvts_ptr->getRawParameterValue("pitchTime");
    float curve  = *apvts_ptr->getRawParameterValue("pitchCurve");
    float velD   = *apvts_ptr->getRawParameterValue("pitchVelDepth");
    bool  glide  = *apvts_ptr->getRawParameterValue("pitchGlide") > 0.5f;

    pitchEnv.noteOn(velocity, isLegato,
                    depth, timeMs * (float)sampleRate / 1000.0f,
                    curve, velD, glide, prevEnv);

    int trigMode = (int)*apvts_ptr->getRawParameterValue("pbTrigger");
    bool retrig  = (trigMode == 0) || !isLegato;

    if (retrig)
    {
        float trimStart = *apvts_ptr->getRawParameterValue("trimStart");
        float trimEnd   = *apvts_ptr->getRawParameterValue("trimEnd");
        int totalA, totalB;
        {
            juce::SpinLock::ScopedLockType sl(bufferLock);
            totalA = bufferA.getNumSamples();
            totalB = bufferB.getNumSamples();
        }
        readPosA = trimStart * (double)totalA;
        readPosB = trimStart * (double)totalB;
    }
    playing = true;
}

void SamplePlayer::noteOff()
{
    if (!apvts_ptr) return;
    int loopMode = (int)*apvts_ptr->getRawParameterValue("pbLoop");
    if (loopMode == 0) return; // one-shot: let it finish
    playing = false;
}

void SamplePlayer::process(juce::AudioBuffer<float>& output,
                            juce::AudioProcessorValueTreeState& apvts)
{
    apvts_ptr = &apvts;

    juce::SpinLock::ScopedTryLockType sl(bufferLock);
    if (!sl.isLocked()) { output.clear(); return; } // UI is loading — skip this block

    if (!playing || bufferA.getNumSamples() == 0)
    {
        output.clear();
        return;
    }

    int numSamples  = output.getNumSamples();
    int numChannels = juce::jmax(1, output.getNumChannels());

    float trimStart = *apvts.getRawParameterValue("trimStart");
    float trimEnd   = *apvts.getRawParameterValue("trimEnd");

    // Clamp so we never divide by zero
    trimEnd = juce::jmax(trimStart + 0.001f, trimEnd);

    int loopMode  = (int)*apvts.getRawParameterValue("pbLoop");
    int direction = (int)*apvts.getRawParameterValue("pbDirection");
    float morphAmt = *apvts.getRawParameterValue("morphAmount");
    bool pitchBypassed = *apvts.getRawParameterValue("pitchBypass") > 0.5f;

    int rootNote  = (int)*apvts.getRawParameterValue("sampleRootNote");
    float depth   = *apvts.getRawParameterValue("pitchDepth");
    float timeMs  = *apvts.getRawParameterValue("pitchTime");
    float curve   = *apvts.getRawParameterValue("pitchCurve");
    float velD    = *apvts.getRawParameterValue("pitchVelDepth");
    float shimmer = *apvts.getRawParameterValue("pitchShimmer");
    float fine    = *apvts.getRawParameterValue("pitchFine");

    int totalA = bufferA.getNumSamples();
    int totalB = bufferB.getNumSamples();

    double startA = trimStart * (double)totalA;
    double endA   = trimEnd   * (double)totalA;
    double startB = trimStart * (double)totalB;
    double endB   = trimEnd   * (double)totalB;
    double rangeA = endA - startA;
    double rangeB = (totalB > 0) ? (endB - startB) : 1.0;

    for (int i = 0; i < numSamples; ++i)
    {
        float pitchShift = 0.0f;
        if (!pitchBypassed)
            pitchShift = pitchEnv.processSample(depth, timeMs, curve, velD, shimmer, fine);
        else
            pitchShift = fine / 100.0f;

        float baseRate  = computePlaybackRate(currentNote, rootNote, pitchShift);
        double increment = (direction == 1) ? -baseRate : baseRate;

        float posNormA = (rangeA > 0.0) ? (float)((readPosA - startA) / rangeA) : 0.0f;
        float posNormB = (rangeB > 0.0 && totalB > 0) ? (float)((readPosB - startB) / rangeB) : 0.0f;
        posNormA = juce::jlimit(0.0f, 1.0f, posNormA);
        posNormB = juce::jlimit(0.0f, 1.0f, posNormB);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float sample = morphEngine.blend(bufferA, posNormA,
                                              bufferB, posNormB,
                                              morphAmt, ch);
            output.setSample(ch, i, sample);
        }

        readPosA += increment;
        if (totalB > 0) readPosB += increment;

        // Loop / one-shot boundary check
        bool pastEnd = (direction != 1) ? (readPosA >= endA) : (readPosA < startA);
        if (pastEnd)
        {
            if (loopMode == 1) // loop
            {
                readPosA = (direction != 1) ? startA : endA - 1;
                if (totalB > 0) readPosB = (direction != 1) ? startB : endB - 1;
            }
            else // one-shot or gate
            {
                playing = false;
                // Zero out remainder of block
                for (int j = i + 1; j < numSamples; ++j)
                    for (int ch = 0; ch < numChannels; ++ch)
                        output.setSample(ch, j, 0.0f);
                break;
            }
        }
    }

    if (totalA > 0 && rangeA > 0.0)
        normalisedPosition.store(juce::jlimit(0.0f, 1.0f,
            (float)((readPosA - startA) / rangeA)));
}

float SamplePlayer::computePlaybackRate(int midiNote, int rootNote,
                                         float pitchShiftSemitones) const
{
    float semitones = (float)(midiNote - rootNote) + pitchShiftSemitones;
    return std::pow(2.0f, semitones / 12.0f);
}

bool SamplePlayer::loadSampleA(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));
    if (!reader) return false;

    juce::AudioBuffer<float> tmp((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&tmp, 0, (int)reader->lengthInSamples, 0, true, true);

    infoA.name          = file.getFileNameWithoutExtension();
    infoA.sampleRate    = reader->sampleRate;
    infoA.bitDepth      = (int)reader->bitsPerSample;
    infoA.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(tmp, reader->sampleRate, infoA);

    {
        juce::SpinLock::ScopedLockType sl(bufferLock);
        bufferA = std::move(tmp);
    }

    playing  = false;
    readPosA = 0.0;
    file.loadFileAsData(rawDataA);
    return true;
}

bool SamplePlayer::loadSampleB(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));
    if (!reader) return false;

    juce::AudioBuffer<float> tmp((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&tmp, 0, (int)reader->lengthInSamples, 0, true, true);

    infoB.name          = file.getFileNameWithoutExtension();
    infoB.sampleRate    = reader->sampleRate;
    infoB.bitDepth      = (int)reader->bitsPerSample;
    infoB.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(tmp, reader->sampleRate, infoB);

    {
        juce::SpinLock::ScopedLockType sl(bufferLock);
        bufferB = std::move(tmp);
    }

    readPosB = 0.0;
    file.loadFileAsData(rawDataB);
    return true;
}

bool SamplePlayer::loadSampleFromBase64(const juce::String& b64, bool isSampleB)
{
    juce::MemoryBlock mb;
    mb.fromBase64Encoding(b64);
    if (mb.isEmpty()) return false;

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(
            std::make_unique<juce::MemoryInputStream>(mb, false)));
    if (!reader) return false;

    juce::AudioBuffer<float> tmp((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&tmp, 0, (int)reader->lengthInSamples, 0, true, true);

    SampleInfo& info = isSampleB ? infoB : infoA;
    info.sampleRate    = reader->sampleRate;
    info.bitDepth      = (int)reader->bitsPerSample;
    info.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(tmp, reader->sampleRate, info);

    {
        juce::SpinLock::ScopedLockType sl(bufferLock);
        if (isSampleB) bufferB = std::move(tmp);
        else           bufferA = std::move(tmp);
    }

    if (isSampleB) { rawDataB = mb; readPosB = 0.0; }
    else           { rawDataA = mb; readPosA = 0.0; }
    return true;
}

juce::String SamplePlayer::getSampleStateA() const
{
    if (rawDataA.isEmpty() || rawDataA.getSize() > 10 * 1024 * 1024) return {};
    return rawDataA.toBase64Encoding();
}

juce::String SamplePlayer::getSampleStateB() const
{
    if (rawDataB.isEmpty() || rawDataB.getSize() > 10 * 1024 * 1024) return {};
    return rawDataB.toBase64Encoding();
}

void SamplePlayer::detectRootNote(juce::AudioBuffer<float>& buf,
                                   double sr, SampleInfo& info)
{
    if (buf.getNumSamples() < 1024) { info.detectedRootNote = 54; return; }

    const float* data = buf.getReadPointer(0);
    int analysisLen = juce::jmin(buf.getNumSamples(), 8192);
    int minPeriod = (int)(sr / 400.0);
    int maxPeriod = (int)(sr / 40.0);

    float maxCorr = 0.0f;
    int   bestPeriod = (int)(sr / 100.0);

    for (int lag = minPeriod; lag < maxPeriod && lag < analysisLen / 2; ++lag)
    {
        float corr = 0.0f;
        for (int n = 0; n < analysisLen - lag; ++n)
            corr += data[n] * data[n + lag];
        if (corr > maxCorr) { maxCorr = corr; bestPeriod = lag; }
    }

    double freq = sr / (double)bestPeriod;
    int midiNote = (int)std::round(69.0 + 12.0 * std::log2(freq / 440.0));
    info.detectedRootNote = juce::jlimit(0, 127, midiNote);
}
