#pragma once

#include "DynCore.h"

/**
    DSP von FH Leveler: Ein-Knopf-Verdichter, ohne Latenz, Kanäle gekoppelt.

    Amount steuert alles auf einmal:  Schwelle  0 .. -36 dBFS (RMS)
                                       Ratio     1:1 .. 4:1, weiches Knie 12 dB
                                       Makeup    gleicht die Absenkung bei -18 dBFS RMS aus (automatisch)
    Speed: langsam (Attack 100 ms / Release 1,5 s) .. schnell (Attack 10 ms / Release 100 ms), logarithmisch.

    Pegel = RMS (20 ms) der lautesten Kanal-Spitze, Absenkung mit Attack/Release geglättet.
    Amount 0 und Output 0 dB: Ausgang bitgenau der Eingang. Alle Regler geglättet.
*/
class LevelerDsp
{
public:
    struct Settings
    {
        float amount = 0.5f;     // 0..1
        float speed = 0.5f;      // 0 = langsam .. 1 = schnell
        float outputDb = 0.0f;   // -24..+24
    };

    static constexpr float referenceDb = -18.0f;
    static constexpr double rmsMs = 20.0;
    static constexpr float kneeDb = 12.0f;

    static float thresholdFor (float amount) noexcept { return -36.0f * amount; }
    static float ratioFor (float amount) noexcept     { return 1.0f + 3.0f * amount; }
    static float attackMsFor (float speed) noexcept   { return 100.0f * std::pow (10.0f / 100.0f, juce::jlimit (0.0f, 1.0f, speed)); }
    static float releaseMsFor (float speed) noexcept  { return 1500.0f * std::pow (100.0f / 1500.0f, juce::jlimit (0.0f, 1.0f, speed)); }

    /** Statische Absenkung in dB für einen RMS-Pegel (ohne Makeup). */
    static float reductionDb (float rmsDb, float amount) noexcept
    {
        return dyn::compressDb (rmsDb, thresholdFor (amount), ratioFor (amount), kneeDb);
    }
    static float makeupDb (float amount) noexcept { return reductionDb (referenceDb, amount); }

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void process (juce::AudioBuffer<float>&, const Settings&);

    float getReductionDb() const noexcept { return env; }   // für Tests
    dyn::Meter meter;

private:
    double sampleRate = 44100.0;
    bool first = true;
    float meanSquare = 0.0f, rmsCoef = 0.0f, env = 0.0f;
    juce::SmoothedValue<float> amount { 0.0f }, output { 0.0f };
};
