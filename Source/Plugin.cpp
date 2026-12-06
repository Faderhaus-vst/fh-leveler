#include "PbPlugin.h"
#include "LevelerDsp.h"
#include "DynDemo.h"

using namespace juce;

/** FH Leveler: Ein-Knopf-Verdichter (Amount, Speed, Output), ohne Latenz. */
class LevelerProcessor : public pb::Processor
{
public:
    LevelerProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::percentParam ("amount", "param.amount", 0.4f));
        layout.add (pb::percentParam ("speed", "param.speed", 0.5f));
        layout.add (pb::dbParam ("output", "param.output", -24.0f, 24.0f, 0.0f));
        return layout;
    }

    Colour getPluginColour() const override { return Colour (0xfff5a524); }   // Schema §4: Leveler

    // Werks-Presets: je Kategorie von sanft bis extrem. Nur Abweichungen vom Standard
    // (Amount 40 %, Speed 50 %, Output 0 dB).
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Gesang", "Gesang leicht glätten",  { { "amount", 25 }, { "speed", 40 }, { "output", 1 } } },
            { "Gesang", "Gesang nach vorn",       { { "amount", 55 }, { "speed", 60 }, { "output", 3 } } },
            { "Gesang", "Sprache gleichmäßig",    { { "amount", 70 }, { "speed", 70 }, { "output", 4 } } },

            { "Spuren", "Akustik ruhig",     { { "amount", 30 }, { "speed", 35 }, { "output", 1.5f } } },
            { "Spuren", "Bass gleichmäßig",  { { "amount", 50 }, { "speed", 30 }, { "output", 2.5f } } },
            { "Spuren", "Synth-Pad flach",   { { "amount", 65 }, { "speed", 20 }, { "output", 3 } } },

            { "Bus", "Mix zusammenhalten",        { { "amount", 20 }, { "speed", 25 }, { "output", 1 } } },
            { "Bus", "Drumbus verdichtet",    { { "amount", 60 }, { "speed", 80 }, { "output", 4 } } },

            { "Kreativ", "Alles gleich laut",     { { "amount", 90 }, { "speed", 90 }, { "output", 4 } } },
            { "Kreativ", "Langsam atmen",         { { "amount", 85 }, { "speed", 5 },  { "output", 3 } } },
        };
    }

    StringArray getEditorParameters() const override { return { "amount", "speed", "output" }; }

    std::unique_ptr<Component> createDisplay() override
    {
        auto d = std::make_unique<pb::HistoryDisplay> ([this] { return dyn::takeFrame (dsp.meter); });
        d->gainRangeDb = 60.0f;                       // GR-Meter auf der Pegelskala (Alu v2)
        d->look = pb::HistoryDisplay::Look::lines;        // 7a: Eingang weiß 30 %, Ausgang pc, Legende EIN/AUS
        pb::setTooltipKey (*d, "tip.history");

        if (dyn::demoRequested())
        {
            auto demo = std::make_unique<LevelerDsp>();
            demo->prepare (48000.0, 1600, 2);
            const auto s = settings();
            d->fill (dyn::demoFrames ([&] (AudioBuffer<float>& b) { demo->process (b, s); },
                                      [&] { return dyn::takeFrame (demo->meter); }));
        }
        return d;
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override { dsp.process (buffer, settings()); }

private:
    LevelerDsp::Settings settings() const
    {
        LevelerDsp::Settings s;
        s.amount = param ("amount");
        s.speed = param ("speed");
        s.outputDb = param ("output");
        return s;
    }

    LevelerDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LevelerProcessor(); }
