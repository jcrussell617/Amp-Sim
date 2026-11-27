#pragma once
#include <array>
#include <cmath>
#include <cstddef>

// Four-times oversampling with matched, symmetric 129-tap FIR filters.
// Interpolation uses polyphase convolution; decimation computes one output.
// Fixed storage: process() never allocates. One instance per audio channel.
class Oversampling4x
{
public:
    static constexpr int factor = 4;
    static constexpr int taps = 129;
    static constexpr int latencySamples = (taps - 1) / factor; // 32 base-rate samples

    void prepare() noexcept
    {
        constexpr double pi = 3.14159265358979323846;
        // Cutoff is in cycles per oversampled sample (0.4 * base sample rate).
        constexpr double cutoff = 0.1;
        double sum = 0.0;
        for (int i = 0; i < taps; ++i)
        {
            const int distance = i - (taps - 1) / 2;
            const double sinc = distance == 0 ? 2.0 * cutoff
                : std::sin(2.0 * pi * cutoff * distance) / (pi * distance);
            const double window = 0.42 - 0.5 * std::cos(2.0 * pi * i / (taps - 1))
                + 0.08 * std::cos(4.0 * pi * i / (taps - 1));
            coefficients[static_cast<size_t>(i)] = sinc * window;
            sum += sinc * window;
        }
        for (auto& coefficient : coefficients)
            coefficient /= sum;
        reset();
    }

    void reset() noexcept
    {
        inputHistory.fill(0.0f);
        outputHistory.fill(0.0f);
        inputPosition = outputPosition = 0;
    }

    template<class Nonlinearity>
    float process(float input, Nonlinearity&& nonlinearity) noexcept
    {
        inputHistory[static_cast<size_t>(inputPosition)] = input;
        // Consume phases 0..3 and emit phase 0 of the filtered output.
        // Choosing the same phase at each end gives an integer 32-sample delay.
        float result = 0.0f;
        for (int phase = 0; phase < factor; ++phase)
        {
            double interpolated = 0.0;
            for (int tap = phase, age = 0; tap < taps; tap += factor, ++age)
            {
                const auto index = static_cast<size_t>(
                    (inputPosition - age + historySize) % historySize);
                interpolated += coefficients[static_cast<size_t>(tap)] * inputHistory[index];
            }
            outputHistory[static_cast<size_t>(outputPosition)] =
                nonlinearity(static_cast<float>(factor * interpolated));
            if (phase == 0)
            {
                double filtered = 0.0;
                for (int tap = 0; tap < taps; ++tap)
                {
                    const auto index = static_cast<size_t>(
                        (outputPosition - tap + taps) % taps);
                    filtered += coefficients[static_cast<size_t>(tap)] * outputHistory[index];
                }
                result = static_cast<float>(filtered);
            }
            outputPosition = (outputPosition + 1) % taps;
        }
        inputPosition = (inputPosition + 1) % historySize;
        return result;
    }

private:
    static constexpr int historySize = (taps + factor - 1) / factor;
    std::array<double, taps> coefficients {};
    std::array<float, historySize> inputHistory {};
    std::array<float, taps> outputHistory {};
    int inputPosition = 0, outputPosition = 0;
};
