// Messprogramm für FH Leveler - läuft im Release-CI, Release nur wenn alles grün ist.
#include "LevelerDsp.h"
#include "PbTest.h"
#include <memory>

using namespace pbtest;

namespace
{
    constexpr double sr = 48000.0;

    std::unique_ptr<LevelerDsp> make()
    {
        auto d = std::make_unique<LevelerDsp>();
        d->prepare (sr, 512, 2);
        return d;
    }

    /** Ton mit Pegelsprung: erst 'loDb', ab 'switchAt' Sekunden 'hiDb' (Spitze), danach wieder 'loDb' ab 'backAt'. */
    Buffer stepTone (float loDb, float hiDb, double switchAt, double backAt, double seconds)
    {
        auto b = sine (1000.0, seconds, sr, 1.0f);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = i / sr;
            const float g = juce::Decibels::decibelsToGain ((t >= switchAt && t < backAt) ? hiDb : loDb);
            for (int ch = 0; ch < 2; ++ch)
                b.setSample (ch, i, b.getSample (ch, i) * g);
        }
        return b;
    }

    /** Absenkung (dB) je Millisekunde, während das Signal in 1-ms-Blöcken verarbeitet wird. */
    std::vector<float> reductionPerMs (LevelerDsp& d, Buffer& x, const LevelerDsp::Settings& s)
    {
        const int hop = (int) (sr / 1000.0);
        std::vector<float> out;
        Buffer block (2, hop);
        for (int start = 0; start + hop <= x.getNumSamples(); start += hop)
        {
            for (int ch = 0; ch < 2; ++ch)
                block.copyFrom (ch, 0, x, ch, start, hop);
            d.process (block, s);
            for (int ch = 0; ch < 2; ++ch)
                x.copyFrom (ch, start, block, ch, 0, hop);
            out.push_back (d.getReductionDb());
        }
        return out;
    }

    /** Erste Millisekunde ab 'from', in der der Verlauf den Anteil 'fraction' zwischen a und b erreicht. */
    int msToReach (const std::vector<float>& v, int from, float a, float b, float fraction)
    {
        const float target = a + fraction * (b - a);
        for (int k = from; k < (int) v.size(); ++k)
            if ((b > a && v[(size_t) k] >= target) || (b < a && v[(size_t) k] <= target))
                return k - from;
        return -1;
    }
}

int main()
{
    Report r ("FH Leveler");

    // Kennlinie (Amount 50 %): Ausgangspegel = Eingang - statische Absenkung + Auto-Makeup
    {
        LevelerDsp::Settings s;
        s.amount = 0.5f;
        float worst = 0.0f;
        juce::String detail;
        for (float inDb : { -40.0f, -30.0f, -24.0f, -18.0f, -12.0f, -6.0f, 0.0f })
        {
            auto d = make();
            auto x = sine (1000.0, 2.0, sr, juce::Decibels::decibelsToGain (inDb));
            d->process (x, s);
            const float rmsIn = inDb - 3.0103f;
            const float expected = inDb - LevelerDsp::reductionDb (rmsIn, 0.5f) + LevelerDsp::makeupDb (0.5f);
            const float got = peakDb (x, 72000, 24000);
            worst = juce::jmax (worst, std::abs (got - expected));
            detail << fmt (inDb, 0) << "->" << fmt (got, 1) << " ";
        }
        r.check (worst < 0.15f, "Kennlinie Amount 50 %: Abweichung max. " + fmt (worst, 3) + " dB (" + detail.trim() + ")");
    }

    // Verdichtung: 30 dB Pegelunterschied werden bei Amount 100 % deutlich kleiner
    {
        LevelerDsp::Settings s;
        s.amount = 1.0f;
        auto quiet = make();
        auto loud = make();
        auto a = sine (1000.0, 2.0, sr, juce::Decibels::decibelsToGain (-36.0f));
        auto b = sine (1000.0, 2.0, sr, juce::Decibels::decibelsToGain (-6.0f));
        quiet->process (a, s);
        loud->process (b, s);
        const float spread = peakDb (b, 72000, 24000) - peakDb (a, 72000, 24000);
        r.check (spread > 6.0f && spread < 14.0f, "Amount 100 %: 30 dB Unterschied -> " + fmt (spread, 1) + " dB");
    }

    // Amount 0, Output 0 dB: bitgenau, Latenz 0
    {
        auto d = make();
        LevelerDsp::Settings s;
        s.amount = 0.0f;
        auto x = noise (0.5, sr, 0.8f);
        const auto original = x;
        d->process (x, s);
        float diff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < x.getNumSamples(); ++i)
                diff = juce::jmax (diff, std::abs (x.getSample (ch, i) - original.getSample (ch, i)));
        r.check (diff == 0.0f, "Amount 0: Ausgang bitgenau der Eingang (Latenz 0)");
    }

    // Output +6 dB
    {
        auto d = make();
        LevelerDsp::Settings s;
        s.amount = 0.0f;
        s.outputDb = 6.0f;
        auto x = sine (1000.0, 1.0, sr, 0.25f);
        d->process (x, s);
        const float got = peakDb (x, 24000, 12000);
        r.check (near (got, -12.04f + 6.0f, 0.05f), "Output +6 dB: Spitze " + fmt (got) + " dB (soll -6,0)");
    }

    // Zeiten: Speed schnell / langsam, Pegelsprung -40 -> -6 dB und zurück (Amount 100 %)
    {
        int attack[2] {}, release[2] {};
        float grHi = 0.0f;
        for (int k = 0; k < 2; ++k)
        {
            auto d = make();
            LevelerDsp::Settings s;
            s.amount = 1.0f;
            s.speed = k == 0 ? 1.0f : 0.0f;
            auto x = stepTone (-40.0f, -6.0f, 1.0, 4.0, 9.0);
            const auto gr = reductionPerMs (*d, x, s);
            const float lo = gr[999], hi = gr[3999];
            grHi = hi;
            attack[k] = msToReach (gr, 1000, lo, hi, 0.63f);
            release[k] = msToReach (gr, 4000, hi, gr[8999], 0.63f);
        }
        r.check (attack[0] >= 8 && attack[0] <= 45, "Speed schnell: Attack (63 %) " + juce::String (attack[0]) + " ms (Regler 10 ms + RMS 20 ms)");
        // RMS fällt in dB gleichmäßig (4,3 dB je 20 ms) - bei 30 dB Sprung bestimmt das das schnellste Release mit
        r.check (release[0] >= 100 && release[0] <= 220, "Speed schnell: Release (63 %) " + juce::String (release[0]) + " ms (Regler 100 ms + RMS-Abklingen)");
        r.check (attack[1] >= 90 && attack[1] <= 140, "Speed langsam: Attack (63 %) " + juce::String (attack[1]) + " ms (Regler 100 ms)");
        r.check (release[1] >= 1350 && release[1] <= 1700, "Speed langsam: Release (63 %) " + juce::String (release[1]) + " ms (Regler 1500 ms)");
        r.check (grHi > 15.0f, "Absenkung bei -6 dB Spitze, Amount 100 %: " + fmt (grHi, 1) + " dB");
    }

    // Amount drehen während ein Ton läuft: kein Sprung
    {
        auto d = make();
        auto x = sine (200.0, 2.0, sr, 0.5f);
        const int half = x.getNumSamples() / 2;
        juce::AudioBuffer<float> a (x.getArrayOfWritePointers(), 2, 0, half), b (x.getArrayOfWritePointers(), 2, half, half);
        LevelerDsp::Settings s;
        s.amount = 0.0f;
        d->process (a, s);
        s.amount = 1.0f;
        d->process (b, s);
        // Sinus 200 Hz, 0,5: größter natürlicher Schritt 0,013 - mit Makeup bis ~x5
        r.check (maxStep (x) < 0.08f, "Amount 0 -> 100 %: kein Sprung (größter Schritt " + fmt (maxStep (x), 4) + ")");
    }

    // Mono
    {
        auto d = make();
        LevelerDsp::Settings s;
        s.amount = 0.5f;
        auto x = sine (1000.0, 2.0, sr, 0.5f, 1);
        d->process (x, s);
        r.check (allFinite (x) && peak (x, 72000, 24000) > 0.1f, "Mono: läuft, Pegel plausibel");
    }

    // keine ungültigen Werte, Stille bleibt still
    {
        auto d = make();
        LevelerDsp::Settings s;
        s.amount = 1.0f;
        s.speed = 1.0f;
        s.outputDb = 24.0f;
        auto x = noise (1.0, sr, 1.0f);
        d->process (x, s);
        r.check (allFinite (x), "Amount 100 %, Output +24 dB, lautes Rauschen: keine ungültigen Werte");
        auto q = silence (1.0, sr);
        d->process (q, s);
        r.check (peak (q) == 0.0f, "Stille bleibt still");
    }

    return r.finish();
}
