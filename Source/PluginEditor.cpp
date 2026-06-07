#include "PluginEditor.h"

SUB808AudioProcessorEditor::SUB808AudioProcessorEditor(SUB808AudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(920, 680);

    // Add components (back to front)
    // Z-order: shell (back) → panels → overlay (front)
    addAndMakeVisible(shell);
    addAndMakeVisible(header);
    addAndMakeVisible(leftPanel);
    addAndMakeVisible(pitchSection);
    addAndMakeVisible(driveSection);
    addAndMakeVisible(fxStrip);
    addAndMakeVisible(bottomBar);
    addAndMakeVisible(overlay); // added last = drawn on top of all panels

    shell.toBack(); // belt-and-suspenders: ensure shell stays behind

    // Genre selector
    header.onGenreSelected = [this](int genre) {
        processor.applyGenrePreset(genre);
    };

    // Load sample callbacks
    leftPanel.onLoadSample = [this](bool isB) { loadSample(isB); };

    setupAttachments();

    startTimerHz(30); // 30fps UI updates
}

SUB808AudioProcessorEditor::~SUB808AudioProcessorEditor()
{
    stopTimer();
}

void SUB808AudioProcessorEditor::resized()
{
    shell.setBounds(getLocalBounds());
    overlay.setBounds(getLocalBounds());

    // Header: full width, 54px tall
    header.setBounds(0, 0, getWidth(), 54);

    // Bottom bar: full width, 24px
    int bottomH = 24;
    bottomBar.setBounds(0, getHeight() - bottomH, getWidth(), bottomH);

    // FX strip: full width, 130px above bottom bar
    int fxH = 130;
    fxStrip.setBounds(0, getHeight() - bottomH - fxH, getWidth(), fxH);

    // Main content area: between header and fx strip
    int mainTop = 54;
    int mainBottom = getHeight() - bottomH - fxH;
    int mainH = mainBottom - mainTop;

    // Left panel: 230px wide
    int leftW = 230;
    leftPanel.setBounds(0, mainTop, leftW, mainH);

    // Right area
    int rightX = leftW;
    int rightW = getWidth() - leftW;
    int halfH  = mainH / 2;

    pitchSection.setBounds(rightX, mainTop, rightW, halfH);
    driveSection.setBounds(rightX, mainTop + halfH, rightW, mainH - halfH);
}

void SUB808AudioProcessorEditor::timerCallback()
{
    // Update waveform playhead
    leftPanel.waveformDisplay.setPlaybackPosition(
        processor.playbackPosition.load());

    // Update VU meters
    float vu = processor.vuLevel.load();
    bottomBar.setVULevel(vu);

    // CPU load (approximated via atomic from processor)
    bottomBar.setStatus(processor.getSampleRate(),
                         processor.getBlockSize(),
                         processor.cpuLoad.load() * 100.0f);
}

void SUB808AudioProcessorEditor::setupAttachments()
{
    auto& apvts = processor.apvts;

    // Morph
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "morphAmount", leftPanel.getMorphSlider()));

    // Pitch envelope knobs
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchDepth",    pitchSection.knobDepth));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchTime",     pitchSection.knobTime));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchCurve",    pitchSection.knobCurve));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchVelDepth", pitchSection.knobVel));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchShimmer",  pitchSection.knobShimmer));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "pitchFine",     pitchSection.knobFine));

    // Drive knobs
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "driveAmount",   driveSection.knobDrive));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "driveWet",      driveSection.knobWet));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "driveBlend",    driveSection.knobBlend));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "driveBias",     driveSection.knobBias));
    sliderAttachments.push_back(
        std::make_unique<SliderAttachment>(apvts, "driveOutput",   driveSection.knobOutput));

    // FX slots — wet sliders
    const char* fxIDs[] = { "mseq", "chorus", "haas", "transient",
                              "comp", "crusher", "ringmod", "tremolo", "limiter" };
    for (int i = 0; i < 9; ++i)
    {
        if (i < (int)fxStrip.slots.size())
        {
            sliderAttachments.push_back(
                std::make_unique<SliderAttachment>(apvts,
                    juce::String(fxIDs[i]) + "Wet",
                    fxStrip.slots[i]->wetSlider));
        }
    }

    // Pitch bypass
    buttonAttachments.push_back(
        std::make_unique<ButtonAttachment>(apvts, "pitchBypass", pitchSection.bypassButton));
}

void SUB808AudioProcessorEditor::loadSample(bool isSampleB)
{
    auto chooser = std::make_shared<juce::FileChooser>(
        isSampleB ? "Load Sample B" : "Load Sample A",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
        "*.wav;*.aiff;*.flac;*.aif");

    chooser->launchAsync(juce::FileBrowserComponent::openMode |
                          juce::FileBrowserComponent::canSelectFiles,
        [this, isSampleB, chooser](const juce::FileChooser& fc) {
            auto result = fc.getResult();
            if (result.existsAsFile())
            {
                bool ok = isSampleB
                    ? processor.samplePlayer.loadSampleB(result)
                    : processor.samplePlayer.loadSampleA(result);

                if (ok)
                {
                    auto& info = isSampleB ? processor.samplePlayer.infoB
                                           : processor.samplePlayer.infoA;
                    if (!isSampleB)
                        leftPanel.waveformDisplay.setSampleBuffer(
                            &processor.samplePlayer.getSampleBufferA());
                    leftPanel.setRootNoteName(
                        midiNoteToString(info.detectedRootNote));
                }
            }
        });
}

juce::String SUB808AudioProcessorEditor::midiNoteToString(int note) const
{
    static const char* noteNames[] = { "C","C#","D","D#","E","F",
                                        "F#","G","G#","A","A#","B" };
    if (note < 0 || note > 127) return "--";
    return juce::String(noteNames[note % 12]) + juce::String(note / 12 - 1);
}
