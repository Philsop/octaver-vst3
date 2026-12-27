#pragma once

#include <cstddef>
#include <vector>

namespace octaver {

enum class Mode {
    off = 0,
    up = 1,
    down = 2,
    divider = 3
};

class GranularPitchShifter {
public:
    void prepare(double sampleRate);
    void reset();
    float process(float input, float semitones);

private:
    float read(float offset) const;

    std::vector<float> buffer;
    int writeIndex = 0;
    float windowSamples = 1.0f;
    float phase = 0.0f;
};

class OctaveDivider {
public:
    void prepare(double sampleRate);
    void reset();
    float process(float input);

private:
    void analyze();

    static constexpr int decimationFactor = 4;
    static constexpr std::size_t analysisSize = 1024;
    static constexpr int analysisInterval = 512;

    double sampleRate = 44100.0;
    double decimatedSampleRate = 11025.0;
    std::vector<float> decimatedBuffer;
    std::vector<float> analysisSamples;
    std::vector<float> correlations;
    std::size_t decimatedWriteIndex = 0;
    int decimationCount = 0;
    float decimationSum = 0.0f;
    int samplesUntilAnalysis = analysisInterval;
    double sinePhase = 0.0;
    double fundamentalFrequency = 440.0;
    float inputRms = 0.0f;
};

class OctaverDsp {
public:
    void prepare(double sampleRate);
    void reset();
    float process(float input, Mode mode, float mix);

private:
    GranularPitchShifter pitchShifter;
    OctaveDivider divider;
    Mode lastMode = Mode::off;
    float mixState = 0.0f;
    float smoothingCoefficient = 0.001f;
};

}
