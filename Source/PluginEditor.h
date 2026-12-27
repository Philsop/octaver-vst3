#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <memory>

class OctaverAudioProcessorEditor final : public juce::AudioProcessorEditor {
public:
    explicit OctaverAudioProcessorEditor(OctaverAudioProcessor&);
    ~OctaverAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    OctaverAudioProcessor& processor;
    juce::Label modeLabel;
    juce::ComboBox modeBox;
    juce::Label mixLabel;
    juce::Slider mixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OctaverAudioProcessorEditor)
};
