#include "PluginEditor.h"

OctaverAudioProcessorEditor::OctaverAudioProcessorEditor(OctaverAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      processor(processor) {
    modeLabel.setText("Mode", juce::dontSendNotification);
    addAndMakeVisible(modeLabel);

    modeBox.addItemList({ "Off", "Octave Up", "Octave Down", "Octave Divider" }, 1);
    addAndMakeVisible(modeBox);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getValueTreeState(), "mode", modeBox);

    mixLabel.setText("Mix", juce::dontSendNotification);
    addAndMakeVisible(mixLabel);

    mixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    addAndMakeVisible(mixSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getValueTreeState(), "mix", mixSlider);

    setSize(360, 160);
}

OctaverAudioProcessorEditor::~OctaverAudioProcessorEditor() = default;

void OctaverAudioProcessorEditor::paint(juce::Graphics& graphics) {
    graphics.fillAll(juce::Colour(40, 40, 40));
    graphics.setColour(juce::Colours::white);
    graphics.setFont(20.0f);
    graphics.drawText("Octaver", getLocalBounds().removeFromTop(40), juce::Justification::centred);
}

void OctaverAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(40);

    modeLabel.setBounds(area.removeFromTop(20));
    modeBox.setBounds(area.removeFromTop(30));

    area.removeFromTop(20);
    mixLabel.setBounds(area.removeFromTop(20));
    mixSlider.setBounds(area.removeFromTop(30));
}
