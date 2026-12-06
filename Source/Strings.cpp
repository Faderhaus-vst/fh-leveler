// FH Leveler: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
// Preset-Namen: Schlüssel = bisheriger deutscher Name (steht so in gespeicherten Projekten), nie ändern.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter (Host und Editor)
        { "param.amount", "Amount", "Amount" },
        { "param.speed",  "Speed",  "Speed" },
        { "param.output", "Output", "Output" },

        // Anzeige
        // Anzeige (gemeinsame HistoryDisplay)
        { "label.gainHistory", "Gain history", "Gain-Verlauf" },
        { "label.signal", "Signal", "Signal" },
        { "tip.history", "History: input (white line), output (coloured line), gain reduction (from the top)",
                         "Verlauf: Eingang (weiße Linie), Ausgang (farbige Linie), Absenkung (von oben)" },
        { "label.legendIn",  "In",  "Ein" },
        { "label.legendOut", "Out", "Aus" },

        // Preset-Kategorie (nicht im Kit)
        { "Spuren", "Tracks", "Spuren" },

        // Werks-Presets (Schlüssel = bisheriger deutscher Name)
        { "Gesang leicht glätten", "Smooth Vocals",       "Gesang leicht glätten" },
        { "Gesang nach vorn",      "Vocals Upfront",      "Gesang nach vorn" },
        { "Sprache gleichmäßig",   "Even Speech",         "Sprache gleichmäßig" },
        { "Akustik ruhig",         "Calm Acoustic",       "Akustik ruhig" },
        { "Bass gleichmäßig",      "Even Bass",           "Bass gleichmäßig" },
        { "Synth-Pad flach",       "Flat Synth Pad",      "Synth-Pad flach" },
        { "Mix zusammenhalten",    "Mix Glue",            "Mix zusammenhalten" },
        { "Drumbus verdichtet",    "Dense Drum Bus",      "Drumbus verdichtet" },
        { "Alles gleich laut",     "Everything Even",     "Alles gleich laut" },
        { "Langsam atmen",         "Slow Breathing",      "Langsam atmen" },
    };
    return table;
}
