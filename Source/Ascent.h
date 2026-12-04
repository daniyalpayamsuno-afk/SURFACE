#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace surface
{
// The common stereo coefficients preserve centered signals while Side opens.
class Ascent
{
public:
    void prepare(double sampleRate) noexcept
    {
        rate = static_cast<float>(std::max(1000.0, sampleRate));
        highSplit = onePole(2900.0f);
        channels = {};
    }

    float coefficient(float rise) const noexcept
    {
        const auto high = std::min(19000.0f, rate * 0.43f);
        return onePole(160.0f * std::pow(high / 160.0f, rise));
    }

    void process(float* const* audio, int count, int sample, float coefficient,
                 float rise, float clarity, float width, float active) noexcept
    {
        std::array<float, 2> wet {};
        const auto dryFraction = std::clamp((rise - 0.82f) / 0.18f, 0.0f, 1.0f);
        const auto clear = clarity * rise * 0.38f;
        for (int c = 0; c < count; ++c)
        {
            auto& channel = channels[static_cast<std::size_t>(c)];
            const auto dry = audio[c][sample];
            channel.first += coefficient * (dry - channel.first);
            channel.second += coefficient * (channel.first - channel.second);
            const auto opened = channel.second + dryFraction * (dry - channel.second);
            channel.low += highSplit * (opened - channel.low);
            wet[static_cast<std::size_t>(c)] = opened + clear * (opened - channel.low);
        }

        if (count == 2)
        {
            const auto mid = (wet[0] + wet[1]) * 0.5f;
            // Width 75% is neutral at full Rise. No phase decorrelation.
            const auto sideGain = (0.08f + 0.92f * rise)
                                * (width <= 0.75f ? width / 0.75f : 1.0f + (width - 0.75f) * 1.2f);
            const auto side = (wet[0] - wet[1]) * 0.5f * sideGain;
            wet = { mid + side, mid - side };
        }

        for (int c = 0; c < count; ++c)
        {
            auto& dry = audio[c][sample];
            dry += active * (wet[static_cast<std::size_t>(c)] - dry);
        }
    }

private:
    struct Channel { float first = 0, second = 0, low = 0; };
    float onePole(float hz) const noexcept
    {
        return 1.0f - std::exp(-6.28318530718f * hz / rate);
    }

    std::array<Channel, 2> channels {};
    float rate = 48000.0f;
    float highSplit = 0;
};
}
