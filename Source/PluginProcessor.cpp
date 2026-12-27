#include "PluginProcessor.h"
#include "PluginEditor.h"

OctaverAudioProcessor::OctaverAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "Parameters", createParameterLayout()) {
}

OctaverAudioProcessor::~OctaverAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout OctaverAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        "mode",
        "Mode",
        juce::StringArray { "Off", "Octave Up", "Octave Down", "Octave Divider" },
        0));

    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        "mix",
        "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f),
        1.0f));

    return { parameters.begin(), parameters.end() };
}

void OctaverAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    juce::ignoreUnused(samplesPerBlock);
    dsp.clear();

    const int channels = juce::jmax(1, getTotalNumInputChannels());
    for (int channel = 0; channel < channels; ++channel) {
        auto processor = std::make_unique<octaver::OctaverDsp>();
        processor->prepare(sampleRate);
        dsp.push_back(std::move(processor));
    }
}

void OctaverAudioProcessor::releaseResources() {
    for (auto& processor : dsp) {
        processor->reset();
    }
}

bool OctaverAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainInputChannels() == layouts.getMainOutputChannels();
}

void OctaverAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    const int inputChannels = getTotalNumInputChannels();

    for (int channel = inputChannels; channel < numChannels; ++channel) {
        buffer.clear(channel, 0, numSamples);
    }

    const int modeIndex = static_cast<int>(parameters.getRawParameterValue("mode")->load());
    const auto mode = static_cast<octaver::Mode>(juce::jlimit(0, 3, modeIndex));
    const float mix = parameters.getRawParameterValue("mix")->load();

    const int channelsToProcess = juce::jmin(numChannels, inputChannels);
    for (int channel = 0; channel < channelsToProcess; ++channel) {
        if (static_cast<std::size_t>(channel) >= dsp.size()) {
            continue;
        }

        auto* data = buffer.getWritePointer(channel);
        for (int sample = 0; sample < numSamples; ++sample) {
            data[sample] = dsp[static_cast<std::size_t>(channel)]->process(data[sample], mode, mix);
        }
    }
}

juce::AudioProcessorEditor* OctaverAudioProcessor::createEditor() {
    return new OctaverAudioProcessorEditor(*this);
}

bool OctaverAudioProcessor::hasEditor() const {
    return true;
}

const juce::String OctaverAudioProcessor::getName() const {
    return "Octaver";
}

bool OctaverAudioProcessor::acceptsMidi() const {
    return false;
}

bool OctaverAudioProcessor::producesMidi() const {
    return false;
}

double OctaverAudioProcessor::getTailLengthSeconds() const {
    return 0.2;
}

int OctaverAudioProcessor::getNumPrograms() {
    return 1;
}

int OctaverAudioProcessor::getCurrentProgram() {
    return 0;
}

void OctaverAudioProcessor::setCurrentProgram(int index) {
    juce::ignoreUnused(index);
}

const juce::String OctaverAudioProcessor::getProgramName(int index) {
    juce::ignoreUnused(index);
    return {};
}

void OctaverAudioProcessor::changeProgramName(int index, const juce::String& newName) {
    juce::ignoreUnused(index, newName);
}

void OctaverAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OctaverAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName(parameters.state.getType())) {
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new OctaverAudioProcessor();
}
