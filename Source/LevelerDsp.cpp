#include "LevelerDsp.h"

void LevelerDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    rmsCoef = dyn::coefficient (rmsMs, sr);
    amount.reset (sr, 0.05);
    output.reset (sr, 0.05);
    reset();
}

void LevelerDsp::reset()
{
    meanSquare = 0.0f;
    env = 0.0f;
    first = true;
}

void LevelerDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const int numChannels = juce::jmin (2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    if (numChannels <= 0 || n <= 0)
        return;

    const float a = juce::jlimit (0.0f, 1.0f, s.amount);
    if (first)
    {
        amount.setCurrentAndTargetValue (a);
        output.setCurrentAndTargetValue (s.outputDb);
        first = false;
    }
    amount.setTargetValue (a);
    output.setTargetValue (s.outputDb);

    const float attack = dyn::coefficient (attackMsFor (s.speed), sampleRate);
    const float release = dyn::coefficient (releaseMsFor (s.speed), sampleRate);

    auto* l = buffer.getWritePointer (0);
    auto* r = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    float inMax = 0.0f, outMax = 0.0f, grMax = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float x = juce::jmax (std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f);
        inMax = juce::jmax (inMax, x);

        meanSquare = x * x + rmsCoef * (meanSquare - x * x);
        if (meanSquare < 1.0e-20f)
            meanSquare = 0.0f;

        const float am = amount.getNextValue();
        const float outDb = output.getNextValue();

        const float target = am > 0.0f && meanSquare > 1.0e-14f ? reductionDb (10.0f * std::log10 (meanSquare), am) : 0.0f;
        env = target + (target > env ? attack : release) * (env - target);
        if (env < 1.0e-5f)
            env = 0.0f;
        grMax = juce::jmax (grMax, env);

        const float gainDb = (am > 0.0f ? makeupDb (am) : 0.0f) - env + outDb;
        const float g = dyn::fromDb (gainDb);

        l[i] *= g;
        float o = std::abs (l[i]);
        if (r != nullptr)
        {
            r[i] *= g;
            o = juce::jmax (o, std::abs (r[i]));
        }
        outMax = juce::jmax (outMax, o);
    }

    dyn::Meter::raise (meter.input, inMax);
    dyn::Meter::raise (meter.output, outMax);
    dyn::Meter::raise (meter.reduction, grMax);
}
