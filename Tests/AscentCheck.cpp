#include "../Source/Ascent.h"
#include <iostream>

namespace
{
bool near(float a, float b, float tolerance = 0.00001f)
{
    return std::abs(a - b) <= tolerance;
}

bool check(double rate)
{
    surface::Ascent dsp;
    dsp.prepare(rate);
    if (!(dsp.coefficient(0) > 0 && dsp.coefficient(1) > dsp.coefficient(0)
          && dsp.coefficient(1) < 1))
        return false;

    float left = 0.25f, right = -0.5f;
    float* samples[] { &left, &right };
    dsp.process(samples, 2, 0, dsp.coefficient(0), 0, 1, 0, 0);
    if (!near(left, 0.25f) || !near(right, -0.5f))
        return false;

    dsp.process(samples, 2, 0, dsp.coefficient(1), 1, 0, 0.75f, 1);
    if (!near(left, 0.25f) || !near(right, -0.5f))
        return false;

    dsp.process(samples, 2, 0, dsp.coefficient(1), 1, 0, 0, 1);
    if (!near(left, -0.125f) || !near(right, -0.125f))
        return false;

    dsp.prepare(rate);
    for (int i = 0; i < 8192; ++i)
    {
        const auto rise = static_cast<float>(i) / 8191.0f;
        left = right = std::sin(static_cast<float>(i) * 0.3f);
        dsp.process(samples, 2, 0, dsp.coefficient(rise), rise, 1, 1, 1);
        if (!std::isfinite(left) || !near(left, right) || std::abs(left) > 2.0f)
            return false;
    }

    dsp.prepare(rate);
    left = 0.25f;
    dsp.process(samples, 1, 0, dsp.coefficient(1), 1, 0, 0, 1);
    return near(left, 0.25f);
}
}

int main()
{
    for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        if (!check(rate))
        {
            std::cerr << "DSP check failed at " << rate << " Hz\n";
            return 1;
        }
    return 0;
}
