#include "OctaverDsp.h"

#include <algorithm>
#include <cmath>

namespace octaver {
namespace {
constexpr double pi = 3.14159265358979323846;
}

void GranularPitchShifter::prepare(double sampleRate) {
    const double rate = sampleRate > 0.0 ? sampleRate : 44100.0;
    windowSamples = std::max(static_cast<float>(rate * 0.08), 1.0f);

    const std::size_t required = static_cast<std::size_t>(windowSamples * 2.0f + 4.0f);
    std::size_t size = 1;
    while (size < required) {
        size <<= 1;
    }

    buffer.assign(size, 0.0f);
    reset();
}

void GranularPitchShifter::reset() {
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIndex = 0;
    phase = 0.0f;
}

float GranularPitchShifter::read(float offset) const {
    const float size = static_cast<float>(buffer.size());
    float position = static_cast<float>(writeIndex) - offset;
    position = std::fmod(position, size);
    if (position < 0.0f) {
        position += size;
    }

    const auto index1 = static_cast<std::size_t>(position) % buffer.size();
    const auto index2 = (index1 + 1) % buffer.size();
    const float fraction = position - std::floor(position);
    return buffer[index1] + fraction * (buffer[index2] - buffer[index1]);
}

float GranularPitchShifter::process(float input, float semitones) {
    if (buffer.empty()) {
        return input;
    }

    buffer[static_cast<std::size_t>(writeIndex)] = input;

    const float ratio = std::pow(2.0f, semitones / 12.0f);
    phase += (ratio - 1.0f) / windowSamples;
    phase -= std::floor(phase);

    float phase2 = phase + 0.5f;
    if (phase2 >= 1.0f) {
        phase2 -= 1.0f;
    }

    const float offset1 = windowSamples * (1.0f - phase);
    const float offset2 = windowSamples * (1.0f - phase2);
    const float gain1 = 0.5f - 0.5f * std::cos(2.0f * static_cast<float>(pi) * phase);
    const float gain2 = 1.0f - gain1;

    const float output = gain1 * read(offset1) + gain2 * read(offset2);
    writeIndex = (writeIndex + 1) % static_cast<int>(buffer.size());
    return output;
}

void OctaveDivider::prepare(double rate) {
    sampleRate = rate > 0.0 ? rate : 44100.0;
    decimatedSampleRate = sampleRate / static_cast<double>(decimationFactor);
    reset();
}

void OctaveDivider::reset() {
    if (decimatedBuffer.size() != analysisSize) {
        decimatedBuffer.assign(analysisSize, 0.0f);
    } else {
        std::fill(decimatedBuffer.begin(), decimatedBuffer.end(), 0.0f);
    }

    if (analysisSamples.size() != analysisSize) {
        analysisSamples.assign(analysisSize, 0.0f);
    } else {
        std::fill(analysisSamples.begin(), analysisSamples.end(), 0.0f);
    }

    if (correlations.size() < analysisSize) {
        correlations.assign(analysisSize, 0.0f);
    } else {
        std::fill(correlations.begin(), correlations.end(), 0.0f);
    }

    decimatedWriteIndex = 0;
    decimationCount = 0;
    decimationSum = 0.0f;
    samplesUntilAnalysis = analysisInterval;
    sinePhase = 0.0;
    fundamentalFrequency = 440.0;
    inputRms = 0.0f;
}

float OctaveDivider::process(float input) {
    decimationSum += input;
    ++decimationCount;

    if (decimationCount >= decimationFactor) {
        decimatedBuffer[decimatedWriteIndex] = decimationSum / static_cast<float>(decimationFactor);
        decimatedWriteIndex = (decimatedWriteIndex + 1) % analysisSize;
        decimationSum = 0.0f;
        decimationCount = 0;
        --samplesUntilAnalysis;

        if (samplesUntilAnalysis <= 0) {
            analyze();
            samplesUntilAnalysis = analysisInterval;
        }
    }

    sinePhase += fundamentalFrequency * 0.5 / sampleRate;
    sinePhase -= std::floor(sinePhase);
    const float sine = static_cast<float>(std::sin(2.0 * pi * sinePhase));
    return sine * inputRms * 0.7f;
}

void OctaveDivider::analyze() {
    for (std::size_t i = 0; i < analysisSize; ++i) {
        analysisSamples[i] = decimatedBuffer[(decimatedWriteIndex + i) % analysisSize];
    }

    float mean = 0.0f;
    for (float sample : analysisSamples) {
        mean += sample;
    }
    mean /= static_cast<float>(analysisSize);

    float energy = 0.0f;
    for (float& sample : analysisSamples) {
        sample -= mean;
        energy += sample * sample;
    }

    inputRms = std::sqrt(energy / static_cast<float>(analysisSize));
    if (inputRms < 1.0e-5f) {
        return;
    }

    const int minLag = std::max(2, static_cast<int>(decimatedSampleRate / 1000.0));
    const int maxLag = std::min(
        static_cast<int>(analysisSize / 2),
        static_cast<int>(decimatedSampleRate / 50.0));
    if (minLag >= maxLag) {
        return;
    }

    float bestCorrelation = -1.0f;
    int bestLag = minLag;

    for (int lag = minLag; lag <= maxLag; ++lag) {
        double sum = 0.0;
        double energy1 = 0.0;
        double energy2 = 0.0;
        const int count = static_cast<int>(analysisSize) - lag;

        for (int i = 0; i < count; ++i) {
            const float first = analysisSamples[static_cast<std::size_t>(i)];
            const float second = analysisSamples[static_cast<std::size_t>(i + lag)];
            sum += static_cast<double>(first) * second;
            energy1 += static_cast<double>(first) * first;
            energy2 += static_cast<double>(second) * second;
        }

        float correlation = 0.0f;
        if (energy1 > 0.0 && energy2 > 0.0) {
            correlation = static_cast<float>(sum / std::sqrt(energy1 * energy2));
        }

        correlations[static_cast<std::size_t>(lag - minLag)] = correlation;
        if (correlation > bestCorrelation) {
            bestCorrelation = correlation;
            bestLag = lag;
        }
    }

    if (bestCorrelation <= 0.5f) {
        return;
    }

    const float threshold = 0.9f * bestCorrelation;
    int chosenLag = bestLag;
    for (int lag = minLag; lag <= bestLag; ++lag) {
        const float correlation = correlations[static_cast<std::size_t>(lag - minLag)];
        if (correlation >= threshold && correlation > 0.5f) {
            chosenLag = lag;
            break;
        }
    }

    const double fundamental = decimatedSampleRate / static_cast<double>(chosenLag);
    fundamentalFrequency = std::clamp(fundamental, 50.0, 1000.0);
}

void OctaverDsp::prepare(double sampleRate) {
    pitchShifter.prepare(sampleRate);
    divider.prepare(sampleRate);

    const double rate = sampleRate > 0.0 ? sampleRate : 44100.0;
    smoothingCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (0.02 * rate)));
    reset();
}

void OctaverDsp::reset() {
    pitchShifter.reset();
    divider.reset();
    lastMode = Mode::off;
    mixState = 0.0f;
}

float OctaverDsp::process(float input, Mode mode, float mix) {
    if (mode != lastMode) {
        pitchShifter.reset();
        divider.reset();
        lastMode = mode;
    }

    mixState += smoothingCoefficient * (std::clamp(mix, 0.0f, 1.0f) - mixState);

    float wet = input;
    switch (mode) {
        case Mode::up:
            wet = pitchShifter.process(input, 12.0f);
            break;
        case Mode::down:
            wet = pitchShifter.process(input, -12.0f);
            break;
        case Mode::divider:
            wet = divider.process(input);
            break;
        case Mode::off:
            break;
    }

    return input + mixState * (wet - input);
}

}
