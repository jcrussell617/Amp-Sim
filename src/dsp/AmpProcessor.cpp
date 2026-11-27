#include "AmpProcessor.h"
#include <algorithm>
#include <cmath>

void AmpProcessor::Biquad::setNormalized(double b0In, double b1In, double b2In,
                                         double a0In, double a1In, double a2In) noexcept
{
    b0 = static_cast<float>(b0In / a0In);
    b1 = static_cast<float>(b1In / a0In);
    b2 = static_cast<float>(b2In / a0In);
    a1 = static_cast<float>(a1In / a0In);
    a2 = static_cast<float>(a2In / a0In);
}

void AmpProcessor::Biquad::setPeak(double sr, double frequency, double q, float gainDb) noexcept
{
    const auto a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * frequency / sr;
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto cosine = std::cos(omega);
    setNormalized(1.0 + alpha * a, -2.0 * cosine, 1.0 - alpha * a,
                  1.0 + alpha / a, -2.0 * cosine, 1.0 - alpha / a);
}

void AmpProcessor::Biquad::setLowShelf(double sr, double frequency, double q, float gainDb) noexcept
{
    const auto a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * frequency / sr;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto rootAAlpha2 = 2.0 * std::sqrt(a) * alpha;
    setNormalized(a * ((a + 1.0) - (a - 1.0) * cosine + rootAAlpha2),
                  2.0 * a * ((a - 1.0) - (a + 1.0) * cosine),
                  a * ((a + 1.0) - (a - 1.0) * cosine - rootAAlpha2),
                  (a + 1.0) + (a - 1.0) * cosine + rootAAlpha2,
                  -2.0 * ((a - 1.0) + (a + 1.0) * cosine),
                  (a + 1.0) + (a - 1.0) * cosine - rootAAlpha2);
}

void AmpProcessor::Biquad::setHighShelf(double sr, double frequency, double q, float gainDb) noexcept
{
    const auto a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * frequency / sr;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto rootAAlpha2 = 2.0 * std::sqrt(a) * alpha;
    setNormalized(a * ((a + 1.0) + (a - 1.0) * cosine + rootAAlpha2),
                  -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine),
                  a * ((a + 1.0) + (a - 1.0) * cosine - rootAAlpha2),
                  (a + 1.0) - (a - 1.0) * cosine + rootAAlpha2,
                  2.0 * ((a - 1.0) - (a + 1.0) * cosine),
                  (a + 1.0) - (a - 1.0) * cosine - rootAAlpha2);
}

void AmpProcessor::Biquad::setHighPass(double sr, double frequency, double q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * frequency / sr;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) / (2.0 * q);
    setNormalized((1.0 + cosine) / 2.0, -(1.0 + cosine), (1.0 + cosine) / 2.0,
                  1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}

void AmpProcessor::Biquad::setLowPass(double sr, double frequency, double q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * frequency / sr;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) / (2.0 * q);
    setNormalized((1.0 - cosine) / 2.0, 1.0 - cosine, (1.0 - cosine) / 2.0,
                  1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}

float AmpProcessor::Biquad::process(float input) noexcept
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return output;
}

void AmpProcessor::prepare(double newSampleRate, int, int numberOfChannels)
{
    sampleRate = newSampleRate;
    activeChannels = std::clamp(numberOfChannels, 1, maxChannels);

    inputGain.reset(sampleRate, 0.02);
    outputGain.reset(sampleRate, 0.02);
    secondStageGain.reset(sampleRate, 0.02);
    thirdStageGain.reset(sampleRate, 0.02);
    inputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(values.gainDb.load()));
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(values.outputDb.load()));
    updateDriveTargets(true);
    // Fixed voicing coefficients; interstage filters run at four times the sample rate.
    for (int channel = 0; channel < activeChannels; ++channel)
    {
        const auto index = static_cast<size_t>(channel);
        oversampling[index].prepare();
        inputHighPass[index].setHighPass(sampleRate, 70.0, 0.707);
        const auto highRate = sampleRate * Oversampling4x::factor;
        betweenStageHighPass[index].setHighPass(highRate, 150.0, 0.707);
        betweenStageLowPass[index].setLowPass(highRate, 8000.0, 0.707);
        finalStageLowPass[index].setLowPass(highRate, 7000.0, 0.707);
        outputLowPassSecond[index].setLowPass(sampleRate,
            std::min(outputLowPassHz, sampleRate * 0.45), 0.707);
        preBass[index].setLowShelf(sampleRate, preBassFrequencyHz, 0.707, preBassCutDb);
        outputLowPass[index].setLowPass(sampleRate,
                                       std::min(outputLowPassHz, sampleRate * 0.45),
                                       0.707);
    }
    updateFilters();
    reset();
}

void AmpProcessor::reset()
{
    for (int channel = 0; channel < maxChannels; ++channel)
    {
        const auto index = static_cast<size_t>(channel);
        oversampling[index].reset();
        inputHighPass[index].reset();
        betweenStageHighPass[index].reset();
        betweenStageLowPass[index].reset();
        finalStageLowPass[index].reset();
        outputLowPassSecond[index].reset();
        preBass[static_cast<size_t>(channel)].reset();
        outputLowPass[static_cast<size_t>(channel)].reset();
        bass[static_cast<size_t>(channel)].reset();
        mid[static_cast<size_t>(channel)].reset();
        treble[static_cast<size_t>(channel)].reset();
        presence[static_cast<size_t>(channel)].reset();
    }
}

float AmpProcessor::softClip(float sample) noexcept
{
    return std::tanh(sample);
}

void AmpProcessor::updateFilters()
{
    for (int channel = 0; channel < activeChannels; ++channel)
    {
        bass[static_cast<size_t>(channel)].setLowShelf(sampleRate, 120.0, 0.707, values.bassDb.load());
        mid[static_cast<size_t>(channel)].setPeak(sampleRate, 750.0, 0.8, values.midDb.load());
        treble[static_cast<size_t>(channel)].setHighShelf(sampleRate, 3200.0, 0.707, values.trebleDb.load());
        presence[static_cast<size_t>(channel)].setPeak(sampleRate, 4500.0, 1.0, values.presenceDb.load());
    }
}

void AmpProcessor::updateDriveTargets(bool initialise)
{
    const auto gainDb = std::clamp(values.gainDb.load(), 0.0f, 36.0f);
    const auto position = gainDb / 36.0f;
    const auto stageTwo = 1.0f + 5.0f * position;
    const auto stageThree = 1.0f + 1.5f * position;
    if (initialise)
    {
        secondStageGain.setCurrentAndTargetValue(stageTwo);
        thirdStageGain.setCurrentAndTargetValue(stageThree);
    }
    else
    {
        secondStageGain.setTargetValue(stageTwo);
        thirdStageGain.setTargetValue(stageThree);
    }
}

void AmpProcessor::process(juce::AudioBuffer<float>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    inputGain.setTargetValue(juce::Decibels::decibelsToGain(values.gainDb.load()));
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(values.outputDb.load()));
    updateFilters();
    updateDriveTargets(false);

    const auto channels = std::min(buffer.getNumChannels(), activeChannels);
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto in = inputGain.getNextValue();
        const auto out = outputGain.getNextValue();
        const auto driveTwo = secondStageGain.getNextValue();
        const auto driveThree = thirdStageGain.getNextValue();

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto index = static_cast<size_t>(channel);
            // Tighten the input before any nonlinear processing.
            auto value = inputHighPass[index].process(buffer.getSample(channel, sample));
            value = preBass[index].process(value);
            value = oversampling[index].process(value,
                [this, index, in, driveTwo, driveThree](float highRateSample) noexcept
                {
                    auto stage = softClip(highRateSample * in);
                    stage = betweenStageHighPass[index].process(stage);
                    stage = betweenStageLowPass[index].process(stage);
                    stage = softClip(stage * driveTwo);
                    stage = finalStageLowPass[index].process(stage);
                    return softClip(stage * driveThree);
                });
            value = bass[static_cast<size_t>(channel)].process(value);
            value = mid[static_cast<size_t>(channel)].process(value);
            value = treble[static_cast<size_t>(channel)].process(value);
            value = presence[static_cast<size_t>(channel)].process(value);
            // Steeper speaker-like roll-off; not a full cabinet simulation.
            value = outputLowPass[static_cast<size_t>(channel)].process(value);
            value = outputLowPassSecond[index].process(value);
            buffer.setSample(channel, sample, value * out);
        }
    }
}
