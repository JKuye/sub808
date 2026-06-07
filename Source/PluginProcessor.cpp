#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout SUB808AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    using VPI = juce::AudioParameterFloat;
    using IPI = juce::AudioParameterInt;
    using BPI = juce::AudioParameterBool;
    using CPI = juce::AudioParameterChoice;

    auto pid = [](const char* s) { return juce::ParameterID(s, 1); };

    // Sample Engine
    params.push_back(std::make_unique<IPI>(pid("sampleRootNote"), "Root Note", 0, 127, 54));
    params.push_back(std::make_unique<VPI>(pid("morphAmount"),    "Morph A→B", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<IPI>(pid("pbDirection"),    "Playback Direction", 0, 2, 0));
    params.push_back(std::make_unique<IPI>(pid("pbLoop"),         "Loop Mode", 0, 2, 0));
    params.push_back(std::make_unique<IPI>(pid("pbTrigger"),      "Trigger Mode", 0, 1, 0));
    params.push_back(std::make_unique<VPI>(pid("trimStart"),      "Trim Start", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<VPI>(pid("trimEnd"),        "Trim End",   0.0f, 1.0f, 1.0f));

    // Pitch Envelope
    params.push_back(std::make_unique<BPI>(pid("pitchBypass"),   "Pitch Bypass", false));
    params.push_back(std::make_unique<VPI>(pid("pitchDepth"),    "Pitch Depth",
        juce::NormalisableRange<float>(-48.0f, 0.0f), -24.0f));
    params.push_back(std::make_unique<VPI>(pid("pitchTime"),     "Pitch Time",
        juce::NormalisableRange<float>(10.0f, 2000.0f, 0.0f, 0.4f), 480.0f));
    params.push_back(std::make_unique<VPI>(pid("pitchCurve"),    "Curve Shape", 0.0f, 1.0f, 0.4f));
    params.push_back(std::make_unique<VPI>(pid("pitchVelDepth"), "Vel→Depth",   0.0f, 1.0f, 0.62f));
    params.push_back(std::make_unique<BPI>(pid("pitchGlide"),    "Glide Enable", true));
    params.push_back(std::make_unique<VPI>(pid("pitchShimmer"),  "Shimmer Amount", 0.0f, 1.0f, 0.08f));
    params.push_back(std::make_unique<VPI>(pid("pitchFine"),     "Fine Tune",
        juce::NormalisableRange<float>(-100.0f, 100.0f), 0.0f));
    params.push_back(std::make_unique<IPI>(pid("pitchKeyLock"),  "Key Lock", 0, 11, 6));

    // Drive
    params.push_back(std::make_unique<IPI>(pid("driveCircuit"),  "Circuit Model", 0, 2, 0));
    params.push_back(std::make_unique<VPI>(pid("driveAmount"),   "Drive",   0.0f, 1.0f, 0.48f));
    params.push_back(std::make_unique<VPI>(pid("driveWet"),      "Wet",     0.0f, 1.0f, 0.70f));
    params.push_back(std::make_unique<VPI>(pid("driveBlend"),    "Parallel Blend", 0.0f, 1.0f, 0.35f));
    params.push_back(std::make_unique<VPI>(pid("driveBias"),     "Bias",   -1.0f, 1.0f, 0.2f));
    params.push_back(std::make_unique<BPI>(pid("driveEnvFollow"),"Envelope Follow", true));
    params.push_back(std::make_unique<VPI>(pid("driveOutput"),   "Output Gain",
        juce::NormalisableRange<float>(-18.0f, 6.0f), -3.0f));
    params.push_back(std::make_unique<VPI>(pid("driveCrossover"),"Crossover Freq",
        juce::NormalisableRange<float>(40.0f, 400.0f, 0.0f, 0.5f), 80.0f));

    // FX units (bypass + wet for each)
    auto addFXUnit = [&](const char* prefix) {
        params.push_back(std::make_unique<BPI>(pid((std::string(prefix)+"Bypass").c_str()),
            (std::string(prefix)+" Bypass").c_str(), false));
        params.push_back(std::make_unique<VPI>(pid((std::string(prefix)+"Wet").c_str()),
            (std::string(prefix)+" Wet").c_str(), 0.0f, 1.0f, 0.5f));
    };
    addFXUnit("mseq");
    addFXUnit("chorus");
    addFXUnit("haas");
    addFXUnit("transient");
    addFXUnit("comp");
    addFXUnit("crusher");
    addFXUnit("ringmod");
    addFXUnit("tremolo");
    addFXUnit("limiter");

    // MS EQ
    params.push_back(std::make_unique<VPI>(pid("mseqLoWidth"), "Lo Width", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<VPI>(pid("mseqHiWidth"), "Hi Width", 0.0f, 1.0f, 0.5f));

    // Chorus
    params.push_back(std::make_unique<VPI>(pid("chorusRate"),  "Chorus Rate",
        juce::NormalisableRange<float>(0.1f, 5.0f), 1.0f));
    params.push_back(std::make_unique<VPI>(pid("chorusDepth"), "Chorus Depth", 0.0f, 1.0f, 0.3f));
    params.push_back(std::make_unique<VPI>(pid("chorusWidth"), "Chorus Width", 0.0f, 1.0f, 0.5f));

    // Haas
    params.push_back(std::make_unique<VPI>(pid("haasDelay"), "Haas Delay",
        juce::NormalisableRange<float>(5.0f, 35.0f), 15.0f));
    params.push_back(std::make_unique<VPI>(pid("haasPan"),   "Haas Pan", 0.0f, 1.0f, 0.5f));

    // Transient
    params.push_back(std::make_unique<VPI>(pid("transAttack"),  "Trans Attack",  -1.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<VPI>(pid("transSustain"), "Trans Sustain", -1.0f, 1.0f, 0.0f));

    // Comp
    params.push_back(std::make_unique<VPI>(pid("compThresh"),  "Comp Thresh",
        juce::NormalisableRange<float>(-40.0f, 0.0f), -12.0f));
    params.push_back(std::make_unique<VPI>(pid("compRatio"),   "Comp Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f), 4.0f));
    params.push_back(std::make_unique<VPI>(pid("compAttack"),  "Comp Attack",
        juce::NormalisableRange<float>(0.1f, 50.0f), 5.0f));
    params.push_back(std::make_unique<VPI>(pid("compRelease"), "Comp Release",
        juce::NormalisableRange<float>(10.0f, 500.0f), 100.0f));

    // Bitcrusher
    params.push_back(std::make_unique<VPI>(pid("crushBits"), "Crush Bits",
        juce::NormalisableRange<float>(4.0f, 24.0f), 16.0f));
    params.push_back(std::make_unique<VPI>(pid("crushRate"), "Crush Rate", 0.0f, 1.0f, 0.0f));

    // Ring Mod
    params.push_back(std::make_unique<VPI>(pid("ringFreq"), "Ring Freq",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 0.0f, 0.4f), 100.0f));
    params.push_back(std::make_unique<BPI>(pid("ringTrack"), "Ring Track", false));

    // Tremolo
    params.push_back(std::make_unique<IPI>(pid("tremoloRate"),  "Tremolo Rate", 0, 4, 2));
    params.push_back(std::make_unique<VPI>(pid("tremoloDepth"), "Tremolo Depth", 0.0f, 1.0f, 0.5f));

    // Limiter
    params.push_back(std::make_unique<VPI>(pid("limCeiling"), "Lim Ceiling",
        juce::NormalisableRange<float>(-12.0f, 0.0f), -3.0f));
    params.push_back(std::make_unique<VPI>(pid("limRelease"), "Lim Release",
        juce::NormalisableRange<float>(1.0f, 200.0f), 50.0f));

    // FX order string (stored as custom parameter via ValueTree directly)

    return { params.begin(), params.end() };
}

//==============================================================================
SUB808AudioProcessor::SUB808AudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SUB808State", createParameterLayout())
{
    // Listen to parameters that affect DSP structure
    apvts.addParameterListener("driveCircuit",  this);
    apvts.addParameterListener("driveEnvFollow",this);
    apvts.addParameterListener("pitchBypass",   this);
}

SUB808AudioProcessor::~SUB808AudioProcessor()
{
    apvts.removeParameterListener("driveCircuit",  this);
    apvts.removeParameterListener("driveEnvFollow",this);
    apvts.removeParameterListener("pitchBypass",   this);
}

void SUB808AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    samplePlayer.prepare(sampleRate, samplesPerBlock, apvts);
    driveProcessor.prepare(sampleRate, samplesPerBlock);
    fxGraph.prepareAll(sampleRate, samplesPerBlock);
}

void SUB808AudioProcessor::releaseResources() {}

void SUB808AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Clear any unused output channels
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Handle MIDI
    for (const auto meta : midiMessages)
    {
        auto msg = meta.getMessage();
        handleMidiNote(msg);
    }

    // Render sample audio
    samplePlayer.process(buffer, apvts);

    // Update playback position for UI
    playbackPosition.store(samplePlayer.getNormalisedPosition());

    // Drive processor
    driveProcessor.process(buffer, apvts);

    // FX chain
    fxGraph.process(buffer, midiMessages, apvts);

    // VU metering
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    vuLevel.store(peak);
}

void SUB808AudioProcessor::handleMidiNote(const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
    {
        int note = msg.getNoteNumber();
        float velocity = msg.getFloatVelocity();

        bool isLegato = (currentMidiNote >= 0);
        currentMidiNote = note;
        currentVelocity = velocity;

        int triggerMode = (int)*apvts.getRawParameterValue("pbTrigger");
        bool legato = (triggerMode == 1) && isLegato;

        samplePlayer.noteOn(note, velocity, legato);
    }
    else if (msg.isNoteOff())
    {
        if (msg.getNoteNumber() == currentMidiNote)
        {
            int loopMode = (int)*apvts.getRawParameterValue("pbLoop");
            if (loopMode == 2) // Gate mode
                samplePlayer.noteOff();
            currentMidiNote = -1;
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        samplePlayer.noteOff();
        currentMidiNote = -1;
    }
}

void SUB808AudioProcessor::parameterChanged(const juce::String& paramID, float newValue)
{
    juce::ignoreUnused(paramID, newValue);
}

void SUB808AudioProcessor::applyGenrePreset(int genre)
{
    auto setParam = [this](const char* id, float value) {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(
                p->getNormalisableRange().convertTo0to1(value));
    };

    switch (genre)
    {
        case 0: // Trap
            setParam("pitchDepth", -24.0f);
            setParam("pitchTime",   600.0f);
            setParam("pitchCurve",   0.85f);
            setParam("driveCircuit", 0.0f);
            setParam("driveAmount",  0.45f);
            setParam("driveCrossover", 80.0f);
            setParam("chorusWet",    0.5f);
            setParam("compRatio",    4.0f);
            break;
        case 1: // Drill
            setParam("pitchDepth", -18.0f);
            setParam("pitchTime",   300.0f);
            setParam("pitchCurve",   0.95f);
            setParam("driveCircuit", 1.0f);
            setParam("driveAmount",  0.65f);
            setParam("driveCrossover", 100.0f);
            setParam("transAttack",  0.4f);
            setParam("compRatio",    8.0f);
            break;
        case 2: // Jungle
            setParam("pitchDepth", -12.0f);
            setParam("pitchTime",   180.0f);
            setParam("pitchCurve",   0.2f);
            setParam("driveCircuit", 2.0f);
            setParam("driveAmount",  0.55f);
            setParam("driveCrossover", 90.0f);
            setParam("crushBits",   14.0f);
            setParam("tremoloDepth", 0.4f);
            setParam("tremoloRate",  1.0f);
            break;
    }
}

//==============================================================================
void SUB808AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();

    // Embed sample data
    auto sampleStateA = samplePlayer.getSampleStateA();
    auto sampleStateB = samplePlayer.getSampleStateB();
    if (sampleStateA.isNotEmpty())
        state.setProperty("sampleDataA", sampleStateA, nullptr);
    if (sampleStateB.isNotEmpty())
        state.setProperty("sampleDataB", sampleStateB, nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SUB808AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
    {
        auto state = juce::ValueTree::fromXml(*xmlState);
        apvts.replaceState(state);

        auto sampleDataA = state.getProperty("sampleDataA", {}).toString();
        auto sampleDataB = state.getProperty("sampleDataB", {}).toString();
        if (sampleDataA.isNotEmpty()) samplePlayer.loadSampleFromBase64(sampleDataA, false);
        if (sampleDataB.isNotEmpty()) samplePlayer.loadSampleFromBase64(sampleDataB, true);
    }
}

//==============================================================================
juce::AudioProcessorEditor* SUB808AudioProcessor::createEditor()
{
    return new SUB808AudioProcessorEditor(*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SUB808AudioProcessor();
}
