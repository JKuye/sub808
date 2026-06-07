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
    apvts_ptr = &apvts;
    pitchEnv.prepare(sr);
}

void SamplePlayer::noteOn(int midiNote, float velocity, bool isLegato)
{
    currentNote = midiNote;
    currentVelocity = velocity;

    int rootNote = (int)*apvts_ptr->getRawParameterValue("sampleRootNote");

    // For glide, pass current env value
    float prevEnv = pitchEnv.getCurrentValue();
    float depth = *apvts_ptr->getRawParameterValue("pitchDepth");
    float timeMs = *apvts_ptr->getRawParameterValue("pitchTime");
    float curve  = *apvts_ptr->getRawParameterValue("pitchCurve");
    float velD   = *apvts_ptr->getRawParameterValue("pitchVelDepth");
    bool  glide  = (bool)*apvts_ptr->getRawParameterValue("pitchGlide");

    pitchEnv.noteOn(velocity, isLegato, depth, timeMs * (float)sampleRate / 1000.0f,
                    curve, velD, glide, prevEnv);

    int trigMode = (int)*apvts_ptr->getRawParameterValue("pbTrigger");
    bool retrig = (trigMode == 0) || !isLegato;

    if (retrig)
    {
        float trimStart = *apvts_ptr->getRawParameterValue("trimStart");
        float trimEnd   = *apvts_ptr->getRawParameterValue("trimEnd");
        int totalA = bufferA.getNumSamples();
        int totalB = bufferB.getNumSamples();
        readPosA = trimStart * (double)totalA;
        readPosB = trimStart * (double)totalB;
    }
    playing = true;
}

void SamplePlayer::noteOff()
{
    int loopMode = (int)*apvts_ptr->getRawParameterValue("pbLoop");
    if (loopMode == 0) // One-shot: let it finish
        return;
    playing = false;
}

void SamplePlayer::process(juce::AudioBuffer<float>& output,
                            juce::AudioProcessorValueTreeState& apvts)
{
    apvts_ptr = &apvts;

    if (!playing || bufferA.getNumSamples() == 0)
    {
        output.clear();
        return;
    }

    int numSamples  = output.getNumSamples();
    int numChannels = output.getNumChannels();

    float trimStart = *apvts.getRawParameterValue("trimStart");
    float trimEnd   = *apvts.getRawParameterValue("trimEnd");
    int loopMode    = (int)*apvts.getRawParameterValue("pbLoop");
    int direction   = (int)*apvts.getRawParameterValue("pbDirection");
    float morphAmt  = *apvts.getRawParameterValue("morphAmount");
    bool pitchBypassed = (bool)*apvts.getRawParameterValue("pitchBypass");

    int rootNote    = (int)*apvts.getRawParameterValue("sampleRootNote");
    float depth     = *apvts.getRawParameterValue("pitchDepth");
    float timeMs    = *apvts.getRawParameterValue("pitchTime");
    float curve     = *apvts.getRawParameterValue("pitchCurve");
    float velD      = *apvts.getRawParameterValue("pitchVelDepth");
    float shimmer   = *apvts.getRawParameterValue("pitchShimmer");
    float fine      = *apvts.getRawParameterValue("pitchFine");

    int totalA = bufferA.getNumSamples();
    int totalB = bufferB.getNumSamples();
    double startA = trimStart * (double)totalA;
    double endA   = trimEnd   * (double)totalA;
    double startB = trimStart * (double)totalB;
    double endB   = trimEnd   * (double)totalB;

    for (int i = 0; i < numSamples; ++i)
    {
        // Compute pitch shift
        float pitchShift = 0.0f;
        if (!pitchBypassed)
            pitchShift = pitchEnv.processSample(depth, timeMs, curve, velD, shimmer, fine);
        else
            pitchShift = fine / 100.0f;

        float baseRate = computePlaybackRate(currentNote, rootNote, pitchShift);

        // Ping-pong direction toggle (simplified: forward only for now)
        double increment = (direction == 1) ? -baseRate : baseRate;

        // Blend samples
        float posNormA = (totalA > 0) ? (float)((readPosA - startA) / (endA - startA)) : 0.0f;
        float posNormB = (totalB > 0) ? (float)((readPosB - startB) / (endB - startB)) : 0.0f;
        posNormA = juce::jlimit(0.0f, 1.0f, posNormA);
        posNormB = juce::jlimit(0.0f, 1.0f, posNormB);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float sample = morphEngine.blend(bufferA, posNormA,
                                              bufferB, posNormB,
                                              morphAmt, ch);
            output.setSample(ch, i, sample);
        }

        // Advance read positions
        readPosA += increment;
        readPosB += increment * (totalB > 0 ? 1.0 : 0.0);

        // Loop / one-shot logic
        if (direction != 1) // forward
        {
            if (readPosA >= endA)
            {
                if (loopMode == 1) // Loop
                    readPosA = startA;
                else
                    playing = false;
            }
        }
        else // reverse
        {
            if (readPosA < startA)
            {
                if (loopMode == 1)
                    readPosA = endA;
                else
                    playing = false;
            }
        }

        if (!playing) break;
    }

    // Update normalised position for waveform display
    if (totalA > 0 && endA > startA)
    {
        float normPos = (float)((readPosA - startA) / (endA - startA));
        normalisedPosition.store(juce::jlimit(0.0f, 1.0f, normPos));
    }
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

    bufferA.setSize((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&bufferA, 0, (int)reader->lengthInSamples, 0, true, true);

    infoA.name       = file.getFileNameWithoutExtension();
    infoA.sampleRate = reader->sampleRate;
    infoA.bitDepth   = (int)reader->bitsPerSample;
    infoA.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(bufferA, reader->sampleRate, infoA);

    // Cache raw bytes for preset embedding
    file.loadFileAsData(rawDataA);

    readPosA = 0.0;
    return true;
}

bool SamplePlayer::loadSampleB(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));
    if (!reader) return false;

    bufferB.setSize((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&bufferB, 0, (int)reader->lengthInSamples, 0, true, true);

    infoB.name       = file.getFileNameWithoutExtension();
    infoB.sampleRate = reader->sampleRate;
    infoB.bitDepth   = (int)reader->bitsPerSample;
    infoB.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(bufferB, reader->sampleRate, infoB);

    file.loadFileAsData(rawDataB);
    readPosB = 0.0;
    return true;
}

bool SamplePlayer::loadSampleFromBase64(const juce::String& b64, bool isSampleB)
{
    juce::MemoryBlock mb;
    mb.fromBase64Encoding(b64);
    if (mb.isEmpty()) return false;

    juce::MemoryInputStream mis(mb, false);
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(
            std::make_unique<juce::MemoryInputStream>(mb, false)));
    if (!reader) return false;

    juce::AudioBuffer<float>& buf = isSampleB ? bufferB : bufferA;
    SampleInfo& info = isSampleB ? infoB : infoA;

    buf.setSize((int)reader->numChannels, (int)reader->lengthInSamples);
    reader->read(&buf, 0, (int)reader->lengthInSamples, 0, true, true);
    info.sampleRate = reader->sampleRate;
    info.bitDepth   = (int)reader->bitsPerSample;
    info.lengthSeconds = reader->lengthInSamples / reader->sampleRate;
    detectRootNote(buf, reader->sampleRate, info);

    if (isSampleB) rawDataB = mb;
    else           rawDataA = mb;

    return true;
}

juce::String SamplePlayer::getSampleStateA() const
{
    if (rawDataA.isEmpty() || rawDataA.getSize() > 10 * 1024 * 1024)
        return {};
    return rawDataA.toBase64Encoding();
}

juce::String SamplePlayer::getSampleStateB() const
{
    if (rawDataB.isEmpty() || rawDataB.getSize() > 10 * 1024 * 1024)
        return {};
    return rawDataB.toBase64Encoding();
}

void SamplePlayer::detectRootNote(juce::AudioBuffer<float>& buf,
                                   double sr, SampleInfo& info)
{
    // Simple autocorrelation pitch detection
    if (buf.getNumSamples() < 1024) { info.detectedRootNote = 54; return; }

    const float* data = buf.getReadPointer(0);
    int analysisLen = juce::jmin(buf.getNumSamples(), 8192);

    float maxCorr = 0.0f;
    int bestPeriod = (int)(sr / 100.0); // default ~100Hz

    int minPeriod = (int)(sr / 400.0); // 400Hz max
    int maxPeriod = (int)(sr / 40.0);  // 40Hz min

    for (int lag = minPeriod; lag < maxPeriod && lag < analysisLen / 2; ++lag)
    {
        float corr = 0.0f;
        for (int n = 0; n < analysisLen - lag; ++n)
            corr += data[n] * data[n + lag];
        if (corr > maxCorr) { maxCorr = corr; bestPeriod = lag; }
    }

    double freq = sr / (double)bestPeriod;
    double midiNote = 69.0 + 12.0 * std::log2(freq / 440.0);
    info.detectedRootNote = (int)std::round(midiNote);
    info.detectedRootNote = juce::jlimit(0, 127, info.detectedRootNote);
}

