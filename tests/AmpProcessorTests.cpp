#include "dsp/AmpProcessor.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
constexpr int blockSize = 512;
constexpr double pi = 3.14159265358979323846;

void fillSineWave(juce::AudioBuffer<float>& buffer,
                  double sampleRate,
                  double frequency,
                  float amplitude)
{
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto phase =
            2.0 * pi * frequency
            * static_cast<double>(sample)
            / sampleRate;

        const auto value =
            amplitude * static_cast<float>(std::sin(phase));

        for (int channel = 0;
             channel < buffer.getNumChannels();
             ++channel)
        {
            buffer.setSample(channel, sample, value);
        }
    }
}

bool bufferContainsOnlyFiniteSamples(
    const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0;
         channel < buffer.getNumChannels();
         ++channel)
    {
        for (int sample = 0;
             sample < buffer.getNumSamples();
             ++sample)
        {
            if (!std::isfinite(
                    buffer.getSample(channel, sample)))
            {
                return false;
            }
        }
    }

    return true;
}

float getMaximumMagnitude(
    const juce::AudioBuffer<float>& buffer)
{
    float maximum = 0.0f;

    for (int channel = 0;
         channel < buffer.getNumChannels();
         ++channel)
    {
        maximum = std::max(
            maximum,
            buffer.getMagnitude(
                channel,
                0,
                buffer.getNumSamples()));
    }

    return maximum;
}

float getAverageRms(
    const juce::AudioBuffer<float>& buffer)
{
    float total = 0.0f;

    for (int channel = 0;
         channel < buffer.getNumChannels();
         ++channel)
    {
        total += buffer.getRMSLevel(
            channel,
            0,
            buffer.getNumSamples());
    }

    return total
        / static_cast<float>(buffer.getNumChannels());
}

bool channelsMatch(
    const juce::AudioBuffer<float>& buffer,
    float tolerance)
{
    if (buffer.getNumChannels() < 2)
        return false;

    for (int sample = 0;
         sample < buffer.getNumSamples();
         ++sample)
    {
        const auto difference = std::abs(
            buffer.getSample(0, sample)
            - buffer.getSample(1, sample));

        if (difference > tolerance)
            return false;
    }

    return true;
}

// Coherent one-second signals avoid FFT/window leakage at both sample rates.
// Each case uses a new processor and a full second of warmup. Parameters are
// set before prepare(), so gain smoothing does not contaminate measurements.
juce::AudioBuffer<float> renderSignal(double sampleRate, float inputDb,
                                    float gainDb, float outputDb,
                                    bool chord = false,
                                    double frequency = 200.0)
{
    const auto count = static_cast<int>(sampleRate);
    juce::AudioBuffer<float> result(2, count);
    juce::AudioBuffer<float> block(2, blockSize);
    AmpProcessor processor;
    auto& p = processor.parameters();
    p.gainDb.store(gainDb);
    p.outputDb.store(outputDb);
    p.bassDb.store(0.0f);
    p.midDb.store(0.0f);
    p.trebleDb.store(0.0f);
    p.presenceDb.store(0.0f);
    processor.prepare(sampleRate, blockSize, 2);
    const auto amplitude = std::pow(10.0, inputDb / 20.0);

    // First second warms up the processor; second second is measured.
    for (int offset = 0; offset < count * 2;)
    {
        const int length = std::min(blockSize, count * 2 - offset);
        block.setSize(2, length, false, false, true);
        for (int i = 0; i < length; ++i)
        {
            const double t = static_cast<double>(offset + i) / sampleRate;
            double value = std::sin(2.0 * pi * frequency * t);
            if (chord)
            {
                // Synthetic guitar-range triad; not a guitar-tone model.
                value = (std::sin(2.0 * pi * 110.0 * t)
                       + std::sin(2.0 * pi * 165.0 * t)
                       + std::sin(2.0 * pi * 220.0 * t)) / 3.0;
            }
            for (int channel = 0; channel < 2; ++channel)
                block.setSample(channel, i, static_cast<float>(amplitude * value));
        }
        processor.process(block);
        for (int i = 0; i < length; ++i)
            if (offset + i >= count)
                for (int channel = 0; channel < 2; ++channel)
                    result.setSample(channel, offset + i - count,
                                     block.getSample(channel, i));
        offset += length;
    }
    return result;
}

double harmonicAmplitude(const juce::AudioBuffer<float>& buffer,
                         double sampleRate, int harmonic)
{
    double sine = 0.0, cosine = 0.0;
    const int count = buffer.getNumSamples();
    for (int i = 0; i < count; ++i)
    {
        const double phase = 2.0 * pi * 200.0 * harmonic * i / sampleRate;
        const double sample = buffer.getSample(0, i);
        sine += sample * std::sin(phase);
        cosine += sample * std::cos(phase);
    }
    return 2.0 * std::hypot(sine, cosine) / count;
}

double measuredThd(const juce::AudioBuffer<float>& buffer, double sampleRate)
{
    const double fundamental = harmonicAmplitude(buffer, sampleRate, 1);
    // Silence or invalid output must fail, rather than appear perfectly clean.
    if (!std::isfinite(fundamental) || fundamental < 1.0e-10)
        return -1.0;
    double power = 0.0;
    for (int harmonic = 2; harmonic <= 9; ++harmonic)
    {
        const double amplitude = harmonicAmplitude(buffer, sampleRate, harmonic);
        power += amplitude * amplitude;
    }
    return std::sqrt(power) / fundamental;
}

bool runDistortionTests()
{
    bool passed = true;
    const auto check = [&passed](bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAILED: " << message << '\n';
            passed = false;
        }
    };

    for (const double sampleRate : { 44100.0, 48000.0 })
    {
        std::cout << "\nDistortion measurements at " << sampleRate << " Hz\n";
        // Peak levels of the generated input, not RMS levels.
        double weakThd = 0.0, strongThd = 0.0;
        int inputCase = 0;
        for (const float inputDb : { -60.0f, -40.0f, -20.0f })
        {
            auto audio = renderSignal(sampleRate, inputDb, 36.0f, -12.0f);
            const double thd = measuredThd(audio, sampleRate);
            std::cout << "Input " << inputDb << " dBFS peak, gain 36 dB: "
                      << 100.0 * thd << "% THD (harmonics 2-9)\n";
            check(bufferContainsOnlyFiniteSamples(audio),
                  "Input-level sweep produced invalid output");
            check(thd >= 0.0 && std::isfinite(thd),
                  "Input-level sweep has no measurable fundamental");
            if (inputCase == 0) weakThd = thd;
            if (inputCase == 2) strongThd = thd;
            ++inputCase;
        }
        // High-gain stages intentionally saturate weaker input more readily.
        // Still require materially less distortion for very weak input.
        check(weakThd >= 0.0 && weakThd < strongThd * 0.10,
              "Weak and strong input no longer have useful dynamic separation");
        check(strongThd > 0.20,
              "Max gain did not produce substantial distortion on -20 dBFS input");

        double previousThd = -1.0;
        for (const float gainDb : { 0.0f, 12.0f, 24.0f, 36.0f })
        {
            auto audio = renderSignal(sampleRate, -20.0f, gainDb, -12.0f);
            const double thd = measuredThd(audio, sampleRate);
            std::cout << "Gain " << gainDb << " dB, input -20 dBFS peak: "
                      << 100.0 * thd << "% THD\n";
            check(bufferContainsOnlyFiniteSamples(audio)
                      && std::isfinite(thd) && thd >= 0.0,
                  "Gain sweep produced invalid or silent output");
            check(thd > previousThd + 0.0001,
                  "Increasing gain did not increase harmonic distortion");
            if (gainDb > 11.0f && gainDb < 13.0f)
                check(thd > 0.03, "Mid gain did not reach the high-gain target");
            if (gainDb > 23.0f && gainDb < 25.0f)
                check(thd > 0.20, "24 dB did not provide substantial saturation");
            previousThd = thd;
        }

        // Output volume should scale the distorted waveform without changing
        // its shape. This also catches output gain accidentally moved pre-clip.
        auto loud = renderSignal(sampleRate, -20.0f, 36.0f, 0.0f);
        auto quiet = renderSignal(sampleRate, -20.0f, 36.0f, -12.0f);
        const double scale = std::pow(10.0, -12.0 / 20.0);
        double maximumError = 0.0;
        for (int i = 0; i < loud.getNumSamples(); ++i)
            maximumError = std::max(maximumError,
                std::abs(quiet.getSample(0, i) - scale * loud.getSample(0, i)));
        check(bufferContainsOnlyFiniteSamples(loud)
                  && bufferContainsOnlyFiniteSamples(quiet)
                  && maximumError < 0.00001,
              "Output control changed the distortion waveform shape");
        check(std::abs(measuredThd(loud, sampleRate)
                     - measuredThd(quiet, sampleRate)) < 0.0001,
              "Output control changed the harmonic ratio");

        auto chord = renderSignal(sampleRate, -12.0f, 36.0f, -12.0f, true);
        check(bufferContainsOnlyFiniteSamples(chord)
                  && getAverageRms(chord) > 0.01f,
              "Synthetic chord produced invalid or silent output");
        check(channelsMatch(chord, 0.000001f),
              "Synthetic chord stereo channels differ");
        // This bound applies only to neutral EQ and -12 dB output.
        // Allow filter overshoot beyond the raw clipper bound.
        // Boosted EQ/output settings are allowed to exceed digital full scale.
        check(getMaximumMagnitude(chord) <= 0.32f,
              "Neutral-EQ chord exceeded the expected output bound");
    }
    return passed;
}

bool runVoicingTests()
{
    for (const double rate : { 44100.0, 48000.0 })
    {
        // Very small input keeps the clipping stage effectively linear.
        // These checks exercise the entire chain, not coefficient formulas.
        auto low = renderSignal(rate, -60.0f, 0.0f, 0.0f, false, 50.0);
        auto middle = renderSignal(rate, -60.0f, 0.0f, 0.0f, false, 1000.0);
        auto high = renderSignal(rate, -60.0f, 0.0f, 0.0f, false, 12000.0);
        const auto midRms = getAverageRms(middle);
        if (!bufferContainsOnlyFiniteSamples(low)
            || !bufferContainsOnlyFiniteSamples(middle)
            || !bufferContainsOnlyFiniteSamples(high)
            || !(midRms > 0.0005f)
            || !(getAverageRms(low) < midRms * 0.65f)
            || !(getAverageRms(high) < midRms * 0.30f))
        {
            std::cerr << "FAILED: Voicing did not attenuate bass and high frequencies\n";
            return false;
        }

        // Independent per-channel filter state: left audio cannot leak right.
        AmpProcessor processor;
        processor.prepare(rate, blockSize, 2);
        juce::AudioBuffer<float> buffer(2, blockSize);
        fillSineWave(buffer, rate, 110.0, 0.25f);
        buffer.clear(1, 0, blockSize);
        processor.process(buffer);
        if (buffer.getMagnitude(1, 0, blockSize) > 0.000001f)
        {
            std::cerr << "FAILED: Filter state leaked across channels\n";
            return false;
        }
        processor.reset();
        buffer.clear();
        processor.process(buffer);
        if (!bufferContainsOnlyFiniteSamples(buffer)
            || getMaximumMagnitude(buffer) > 0.000001f)
        {
            std::cerr << "FAILED: Reset left stale filter state\n";
            return false;
        }
    }
    return true;
}

// Test the real resampling implementation independently of JUCE.
bool runOversamplingTests()
{
    Oversampling4x oversampler;
    oversampler.prepare();
    double sum = 0.0;
    float maximum = 0.0f;
    int peakIndex = -1;
    for (int i = 0; i < 128; ++i)
    {
        const float value = oversampler.process(i == 0 ? 1.0f : 0.0f,
                                               [](float x) noexcept { return x; });
        sum += value;
        if (std::abs(value) > maximum)
        {
            maximum = std::abs(value);
            peakIndex = i;
        }
    }
    if (peakIndex != AmpProcessor::getLatencySamples() || std::abs(sum - 1.0) > 0.001)
    {
        std::cerr << "FAILED: Resampling delay or unity gain is incorrect\n";
        return false;
    }
    oversampler.reset();
    for (int i = 0; i < 128; ++i)
        if (std::abs(oversampler.process(0.0f, [](float x) noexcept { return x; })) > 0.000001f)
            return false;

    // A 7 kHz clipped sine has a fifth harmonic at 35 kHz, which folds to
    // 13 kHz at 48 kHz without oversampling. Measure that alias directly.
    oversampler.reset();
    constexpr int rate = 48000;
    double rawSine = 0.0, rawCosine = 0.0, osSine = 0.0, osCosine = 0.0;
    for (int i = 0; i < rate * 2; ++i)
    {
        const float input = 4.0f * static_cast<float>(std::sin(2.0 * pi * 7000.0 * i / rate));
        const float raw = std::tanh(input);
        const float filtered = oversampler.process(input, [](float x) noexcept { return std::tanh(x); });
        if (i >= rate)
        {
            const double phase = 2.0 * pi * 13000.0 * i / rate;
            rawSine += raw * std::sin(phase);
            rawCosine += raw * std::cos(phase);
            osSine += filtered * std::sin(phase);
            osCosine += filtered * std::cos(phase);
        }
    }
    const double rawAlias = std::hypot(rawSine, rawCosine);
    const double osAlias = std::hypot(osSine, osCosine);
    std::cout << "Oversampled/raw 13 kHz alias ratio: " << osAlias / rawAlias << '\n';
    if (!(rawAlias > 1.0 && osAlias < rawAlias * 0.10))
    {
        std::cerr << "FAILED: Oversampling did not suppress the selected alias\n";
        return false;
    }
    return true;
}

bool runBlockBoundaryTest()
{
    constexpr int length = 4097;
    juce::AudioBuffer<float> full(2, length);
    fillSineWave(full, 48000.0, 330.0, 0.25f);
    AmpProcessor whole, chunked;
    whole.parameters().gainDb.store(24.0f);
    chunked.parameters().gainDb.store(24.0f);
    whole.prepare(48000.0, blockSize, 2);
    chunked.prepare(48000.0, blockSize, 2);
    whole.process(full);
    for (int offset = 0; offset < length;)
    {
        const int count = std::min(137, length - offset);
        juce::AudioBuffer<float> block(2, count);
        for (int i = 0; i < count; ++i)
            for (int c = 0; c < 2; ++c)
                block.setSample(c, i, 0.25f * static_cast<float>(
                    std::sin(2.0 * pi * 330.0 * (offset + i) / 48000.0)));
        chunked.process(block);
        for (int i = 0; i < count; ++i)
            for (int c = 0; c < 2; ++c)
                if (std::abs(block.getSample(c, i) - full.getSample(c, offset + i)) > 0.000001f)
                {
                    std::cerr << "FAILED: Output depends on callback block boundaries\n";
                    return false;
                }
        offset += count;
    }
    return true;
}

int fail(int code, const char* message)
{
    std::cerr << "FAILED: " << message << '\n';
    return code;
}
}

int main()
{
    // Test 1: basic soft-clipping behavior.
    if (std::abs(AmpProcessor::softClip(0.0f))
        > 0.000001f)
    {
        return fail(1, "Soft clip changed silence");
    }

    if (!(AmpProcessor::softClip(2.0f) < 1.0f
          && AmpProcessor::softClip(2.0f) > 0.0f))
    {
        return fail(
            2,
            "Soft clip did not limit a positive sample");
    }

    if (std::abs(
            AmpProcessor::softClip(-0.5f)
            + AmpProcessor::softClip(0.5f))
        > 0.000001f)
    {
        return fail(
            3,
            "Soft clip is not symmetric");
    }

    // Test 2: silence should remain silent.
    {
        AmpProcessor processor;
        processor.prepare(48000.0, blockSize, 2);

        juce::AudioBuffer<float> buffer(2, blockSize);
        buffer.clear();

        processor.process(buffer);

        if (!bufferContainsOnlyFiniteSamples(buffer))
            return fail(
                4,
                "Silence produced a non-finite sample");

        if (getMaximumMagnitude(buffer) > 0.000001f)
            return fail(
                5,
                "Silence produced audible output");
    }

    // Test 3: extreme settings must remain numerically stable.
    {
        AmpProcessor processor;
        auto& parameters = processor.parameters();

        parameters.gainDb.store(36.0f);
        parameters.bassDb.store(12.0f);
        parameters.midDb.store(12.0f);
        parameters.trebleDb.store(12.0f);
        parameters.presenceDb.store(12.0f);
        parameters.outputDb.store(6.0f);

        processor.prepare(48000.0, blockSize, 2);

        juce::AudioBuffer<float> buffer(2, blockSize);
        fillSineWave(buffer, 48000.0, 440.0, 1.0f);

        processor.process(buffer);

        if (!bufferContainsOnlyFiniteSamples(buffer))
            return fail(
                6,
                "Extreme settings produced NaN or infinity");
    }

    // Test 4: a higher output setting should be louder.
    {
        AmpProcessor quietProcessor;
        AmpProcessor loudProcessor;

        quietProcessor.parameters().gainDb.store(0.0f);
        quietProcessor.parameters().outputDb.store(-24.0f);

        loudProcessor.parameters().gainDb.store(0.0f);
        loudProcessor.parameters().outputDb.store(0.0f);

        quietProcessor.prepare(48000.0, blockSize, 2);
        loudProcessor.prepare(48000.0, blockSize, 2);

        juce::AudioBuffer<float> quietBuffer(2, blockSize);
        juce::AudioBuffer<float> loudBuffer(2, blockSize);

        fillSineWave(
            quietBuffer, 48000.0, 440.0, 0.1f);

        fillSineWave(
            loudBuffer, 48000.0, 440.0, 0.1f);

        quietProcessor.process(quietBuffer);
        loudProcessor.process(loudBuffer);

        const auto quietRms = getAverageRms(quietBuffer);
        const auto loudRms = getAverageRms(loudBuffer);

        if (!(loudRms > quietRms))
            return fail(
                7,
                "Increasing output did not increase RMS level");
    }

    // Test 5: identical stereo inputs should stay identical.
    {
        AmpProcessor processor;
        processor.prepare(48000.0, blockSize, 2);

        juce::AudioBuffer<float> buffer(2, blockSize);
        fillSineWave(buffer, 48000.0, 220.0, 0.25f);

        processor.process(buffer);

        if (!channelsMatch(buffer, 0.000001f))
            return fail(
                8,
                "Identical stereo channels no longer match");
    }

    // Test 6: common sample rates should both work.
    {
        constexpr double sampleRates[] =
        {
            44100.0,
            48000.0
        };

        for (const auto sampleRate : sampleRates)
        {
            AmpProcessor processor;
            processor.prepare(
                sampleRate,
                blockSize,
                2);

            juce::AudioBuffer<float> buffer(
                2,
                blockSize);

            fillSineWave(
                buffer,
                sampleRate,
                440.0,
                0.25f);

            processor.process(buffer);

            if (!bufferContainsOnlyFiniteSamples(buffer))
                return fail(
                    9,
                    "A sample rate produced invalid output");
        }
    }

    if (!runOversamplingTests() || !runBlockBoundaryTest())
        return 12;

    if (!runVoicingTests())
        return 11;

    if (!runDistortionTests())
        return 10;

    std::cout << "All AmpProcessor tests passed\n";
    return 0;
}
