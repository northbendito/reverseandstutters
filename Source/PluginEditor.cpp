#include "PluginProcessor.h"
#include "PluginEditor.h"

ReverseAndStuttersAudioProcessorEditor::ReverseAndStuttersAudioProcessorEditor (ReverseAndStuttersAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (680, 620);

    modeBox.addItemList ({ "REVERSE", "STUTTERS" }, 1);
    addAndMakeVisible (modeBox);

    timeSigBox.addItemList ({ "4/4", "3/4", "6/8" }, 1);
    addAndMakeVisible (timeSigBox);

    bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
    bpmSlider.setTextValueSuffix (" BPM");
    addAndMakeVisible (bpmSlider);

    captureButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xfff7e359));
    captureButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff141518));
    captureButton.onClick = [this] { audioProcessor.triggerCapture(); };
    addAndMakeVisible (captureButton);

    previewButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1e24));
    previewButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    previewButton.onClick = [this] { audioProcessor.togglePreview(); };
    addAndMakeVisible (previewButton);

    dragButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1e24));
    dragButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xfff7e359));
    dragButton.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (dragButton);

    rateBox.addItemList ({ "1/4", "1/8", "1/16", "1/32" }, 1);
    addAndMakeVisible (rateBox);
    rateLabel.setText ("RATE", juce::dontSendNotification);
    addAndMakeVisible (rateLabel);

    initKnob (repeatsSlider, repeatsLabel, "REPEATS", "");
    initKnob (buildSlider, buildLabel, "BUILD", " %");
    initKnob (gateSlider, gateLabel, "GATE", " %");
    initKnob (fadeInSlider, fadeInLabel, "FADE IN", " %");
    initKnob (filterSlider, filterLabel, "FILTER", " %");

    phoneButton.setClickingTogglesState (true);
    addAndMakeVisible (phoneButton);

    colorReverseBox.addItemList ({ "OFF", "FULL", "TAIL" }, 1);
    addAndMakeVisible (colorReverseBox);
    colorReverseLabel.setText ("REVERSE", juce::dontSendNotification);
    addAndMakeVisible (colorReverseLabel);

    initKnob (panSlider, panLabel, "PAN", " %");
    initKnob (pitchSlider, pitchLabel, "PITCH", " st");

    lowCutButton.setClickingTogglesState (true);
    addAndMakeVisible (lowCutButton);

    initKnob (swellSlider, swellLabel, "SWELL", " %");
    initKnob (outputSlider, outputLabel, "OUTPUT", " dB");

    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "mainMode", modeBox);
    timeSigAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "timeSig", timeSigBox);
    bpmAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "bpm", bpmSlider);
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "stutterRate", rateBox);
    repeatsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "stutterRepeats", repeatsSlider);
    buildAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "stutterBuild", buildSlider);
    gateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "stutterGate", gateSlider);
    fadeInAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "stutterFadeIn", fadeInSlider);
    filterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "stutterFilter", filterSlider);
    phoneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "colorPhone", phoneButton);
    colorReverseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "colorReverse", colorReverseBox);
    panAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "colorPan", panSlider);
    pitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "colorPitch", pitchSlider);
    lowCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "outputLowCut", lowCutButton);
    swellAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "outputSwell", swellSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "outputGainDb", outputSlider);

    startTimerHz (24);
}

ReverseAndStuttersAudioProcessorEditor::~ReverseAndStuttersAudioProcessorEditor()
{
    stopTimer();
}

void ReverseAndStuttersAudioProcessorEditor::timerCallback()
{
    if (audioProcessor.isCapturingAudio())
        captureButton.setButtonText ("STOP CAPTURE");
    else
        captureButton.setButtonText ("CAPTURE");

    previewButton.setButtonText (audioProcessor.isPreviewingAudio() ? "STOP PREVIEW" : "PREVIEW");
    repaint (18, 74, getWidth() - 36, 145);
}

void ReverseAndStuttersAudioProcessorEditor::initKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, const juce::String& suffix)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 18);
    slider.setTextValueSuffix (suffix);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

bool ReverseAndStuttersAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac"))
            return true;
    return false;
}

void ReverseAndStuttersAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (! files.isEmpty())
    {
        audioProcessor.loadAudioFile (juce::File (files[0]));
        repaint();
    }
}

void ReverseAndStuttersAudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (dragButton.getBounds().contains (event.getMouseDownPosition()) && audioProcessor.hasCapturedAudio())
    {
        auto exported = audioProcessor.exportProcessedAudioToTempFile();
        if (exported.existsAsFile())
            performExternalDragDropOfFiles ({ exported.getFullPathName() }, false);
    }
}

void ReverseAndStuttersAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xfff7e359));

    g.setColour (juce::Colour (0xff141518));
    g.fillRoundedRectangle (18.0f, 74.0f, static_cast<float> (getWidth() - 36), 145.0f, 18.0f);

    g.setColour (juce::Colour (0xffe8cf3f));
    g.fillRoundedRectangle (18.0f, 290.0f, static_cast<float> (getWidth() - 36), 145.0f, 18.0f);
    g.fillRoundedRectangle (18.0f, 448.0f, 360.0f, 152.0f, 18.0f);
    g.fillRoundedRectangle (392.0f, 448.0f, 270.0f, 152.0f, 18.0f);

    g.setColour (juce::Colour (0xff141518));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("REVERSE & STUTTERS", 18, 16, 260, 42, juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("STUTTER", 32, 296, 120, 20, juce::Justification::centredLeft);
    g.drawText ("COLOR", 32, 454, 120, 20, juce::Justification::centredLeft);
    g.drawText ("OUTPUT", 406, 454, 120, 20, juce::Justification::centredLeft);

    // Estado en la esquina superior izquierda de la pantalla oscura
    juce::String statusText = "NO CAPTURE";
    juce::Colour statusCol = juce::Colour (0xff9aa4b2);
    if (audioProcessor.isCapturingAudio())
    {
        statusText = "CAPTURING...";
        statusCol = juce::Colours::red;
    }
    else if (audioProcessor.hasCapturedAudio())
    {
        statusText = audioProcessor.isPreviewingAudio() ? "PLAYING CAPTURE" : "CAPTURED READY";
        statusCol = juce::Colour (0xfff7e359);
    }

    g.setColour (statusCol);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText (statusText, 34, 84, 180, 18, juce::Justification::centredLeft);

    // Aro central reactivo al nivel de entrada
    const float lvl = juce::jlimit (0.0f, 1.0f, audioProcessor.getInputLevel() * 2.5f);
    const float radius = 32.0f + lvl * 14.0f;
    g.setColour (audioProcessor.isCapturingAudio() ? juce::Colours::red : juce::Colour (0xfff7e359));
    g.drawEllipse (static_cast<float> (getWidth()) * 0.5f - radius, 142.0f - radius, radius * 2.0f, radius * 2.0f, 3.0f + lvl * 2.0f);

    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Pulsa CAPTURE y reproduce la voz, o arrastra aqui un audio",
                40, 190, getWidth() - 80, 20, juce::Justification::centred);
}

void ReverseAndStuttersAudioProcessorEditor::resized()
{
    bpmSlider.setBounds (280, 22, 150, 28);
    timeSigBox.setBounds (440, 22, 75, 28);
    modeBox.setBounds (526, 20, 136, 32);

    captureButton.setBounds (18, 232, 180, 44);
    previewButton.setBounds (210, 232, 180, 44);
    dragButton.setBounds (402, 232, 260, 44);

    rateLabel.setBounds (32, 322, 75, 18);
    rateBox.setBounds (32, 344, 82, 28);

    const int kxStart = 128;
    const int kw = 86;
    const int kh = 92;
    repeatsLabel.setBounds (kxStart, 318, kw, 16);
    repeatsSlider.setBounds (kxStart, 336, kw, kh);

    buildLabel.setBounds (kxStart + 92, 318, kw, 16);
    buildSlider.setBounds (kxStart + 92, 336, kw, kh);

    gateLabel.setBounds (kxStart + 184, 318, kw, 16);
    gateSlider.setBounds (kxStart + 184, 336, kw, kh);

    fadeInLabel.setBounds (kxStart + 276, 318, kw, 16);
    fadeInSlider.setBounds (kxStart + 276, 336, kw, kh);

    filterLabel.setBounds (kxStart + 368, 318, kw, 16);
    filterSlider.setBounds (kxStart + 368, 336, kw, kh);

    phoneButton.setBounds (32, 482, 85, 28);
    colorReverseLabel.setBounds (32, 518, 85, 16);
    colorReverseBox.setBounds (32, 536, 85, 28);

    panLabel.setBounds (132, 476, 86, 16);
    panSlider.setBounds (132, 494, 86, 94);

    pitchLabel.setBounds (226, 476, 86, 16);
    pitchSlider.setBounds (226, 494, 86, 94);

    lowCutButton.setBounds (406, 484, 90, 28);
    swellLabel.setBounds (502, 476, 76, 16);
    swellSlider.setBounds (502, 494, 76, 94);

    outputLabel.setBounds (582, 476, 76, 16);
    outputSlider.setBounds (582, 494, 76, 94);
}
