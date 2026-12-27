#include "OctaverDsp.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace {
constexpr double pi = 3.14159265358979323846;

float sineSample(int index, double frequency, double sampleRate) {
    return static_cast<float>(std::sin(2.0 * pi * frequency * index / sampleRate));
}

double estimateFrequency(const std::vector<float>& samples) {
    int crossings = 0;

    for (std::size_t i = 1; i < samples.size(); ++i) {
        if ((samples[i - 1] < 0.0f && samples[i] >= 0.0f) ||
            (samples[i - 1] >= 0.0f && samples[i] < 0.0f)) {
            ++crossings;
        }
    }

    return static_cast<double>(crossings) * 44100.0 / (2.0 * samples.size());
}

bool testOffPassthrough() {
    octaver::OctaverDsp dsp;
    dsp.prepare(44100.0);

    for (int i = 0; i < 44100; ++i) {
        const float input = sineSample(i, 440.0, 44100.0);
        const float output = dsp.process(input, octaver::Mode::off, 1.0f);
        if (output != input) {
            std::cerr << "Off mode must be transparent\n";
            return false;
        }
    }

    return true;
}

bool testZeroMixPassthrough() {
    const octaver::Mode modes[] = {
        octaver::Mode::up,
        octaver::Mode::down,
        octaver::Mode::divider
    };

    for (auto mode : modes) {
        octaver::OctaverDsp dsp;
        dsp.prepare(44100.0);

        for (int i = 0; i < 44100; ++i) {
            const float input = sineSample(i, 440.0, 44100.0);
            const float output = dsp.process(input, mode, 0.0f);
            if (output != input) {
                std::cerr << "Zero mix must be transparent\n";
                return false;
            }
        }
    }

    return true;
}

bool testActiveModesProduceFiniteSignal() {
    const octaver::Mode modes[] = {
        octaver::Mode::up,
        octaver::Mode::down,
        octaver::Mode::divider
    };

    for (auto mode : modes) {
        octaver::OctaverDsp dsp;
        dsp.prepare(44100.0);
        bool hasSignal = false;

        for (int i = 0; i < 44100 * 2; ++i) {
            const float input = 0.5f * sineSample(i, 220.0, 44100.0);
            const float output = dsp.process(input, mode, 1.0f);

            if (!std::isfinite(output)) {
                std::cerr << "Active mode produced a non-finite sample\n";
                return false;
            }

            if (i > 44100 && std::abs(output) > 1.0e-4f) {
                hasSignal = true;
            }
        }

        if (!hasSignal) {
            std::cerr << "Active mode produced silence\n";
            return false;
        }
    }

    return true;
}
bool testOctaveFrequencies() {
    struct TestCase {
        octaver::Mode mode;
        double minimumFrequency;
        double maximumFrequency;
    };

    const TestCase cases[] = {
        { octaver::Mode::up, 800.0, 950.0 },
        { octaver::Mode::down, 180.0, 250.0 },
        { octaver::Mode::divider, 180.0, 250.0 }
    };

    for (const auto& testCase : cases) {
        octaver::OctaverDsp dsp;
        dsp.prepare(44100.0);
        std::vector<float> output;
        output.reserve(44100 * 3);

        for (int i = 0; i < 44100 * 3; ++i) {
            const float input = 0.5f * sineSample(i, 440.0, 44100.0);
            output.push_back(dsp.process(input, testCase.mode, 1.0f));
        }

        const std::vector<float> tail(output.end() - 44100, output.end());
        const double frequency = estimateFrequency(tail);

        if (frequency < testCase.minimumFrequency || frequency > testCase.maximumFrequency) {
            std::cerr << "Unexpected octave frequency: " << frequency << " Hz\n";
            return false;
        }
    }

    return true;
}
}

int main() {
    if (!testOffPassthrough() || !testZeroMixPassthrough() ||
        !testActiveModesProduceFiniteSignal() || !testOctaveFrequencies()) {
        return 1;
    }

    std::cout << "All DSP tests passed\n";
    return 0;
}
