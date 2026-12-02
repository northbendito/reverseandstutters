#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ReverseAndStuttersAudioProcessorEditor : public juce::AudioProcessorEditor,
                                               public juce::FileDragAndDropTarget,
                                               public juce::DragAndDropContainer,
                                               private juce::Timer
{
public:
    explicit ReverseAndStuttersAudioProcessorEditor (ReverseAndStuttersAudioProcessor&);
    ~ReverseAndStuttersAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDrag (const juce::MouseEvent& event) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void initKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, const juce::String& suffix);

    ReverseAndStuttersAudioProcessor& audioProcessor;

    juce::ComboBox modeBox;
    juce::ComboBox timeSigBox;
    juce::Slider bpmSlider;

    juce::TextButton captureButton { "CAPTURE" };
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton dragButton { "DRAG TO DAW" };

    juce::ComboBox rateBox;
    juce::Label rateLabel;

    juce::Slider repeatsSlider, buildSlider, gateSlider, fadeInSlider, filterSlider;
    juce::Label repeatsLabel, buildLabel, gateLabel, fadeInLabel, filterLabel;

    juce::ToggleButton phoneButton { "PHONE" };
    juce::ComboBox colorReverseBox;
    juce::Slider panSlider, pitchSlider;
    juce::Label colorReverseLabel, panLabel, pitchLabel;

    juce::ToggleButton lowCutButton { "LOW CUT" };
    juce::Slider swellSlider, outputSlider;
    juce::Label swellLabel, outputLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> timeSigAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> repeatsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> buildAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fadeInAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phoneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> colorReverseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lowCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> swellAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseAndStuttersAudioProcessorEditor)
};
