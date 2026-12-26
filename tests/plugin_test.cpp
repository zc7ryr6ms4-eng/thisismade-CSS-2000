// Prueft das ganze Plugin ohne DAW und zeichnet das Vorschaubild:  plugin_test [bild.png]
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
using namespace juce;
static int fails = 0;
static void check (const String& n, bool ok, const String& info = {}) { if (! ok) ++fails; std::cout << (ok ? "ok      " : "FEHLER  ") << n << "  " << info << std::endl; }
static float setBy (Css2000Processor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); return q->convertFrom0to1 (q->getValue()); }

static void music (AudioBuffer<float>& b, int64& t, double fs, float gain)
{
    for (int i = 0; i < b.getNumSamples(); ++i, ++t)
    {
        const double s = (double) t / fs, beat = std::fmod (s, 0.5);
        const float v = gain * (float) (std::exp (-beat * 9) * std::sin (2 * MathConstants<double>::pi * 70 * beat) + 0.25 * std::sin (2 * MathConstants<double>::pi * 440 * s) + 0.12 * std::sin (2 * MathConstants<double>::pi * 3100 * s));
        for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, v * (c ? 0.85f : 1.0f));
    }
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    MidiBuffer midi;
    {
        bool fin = true, exact = true; float loud = 0;
        Css2000Processor p; p.prepareToPlay (48000, 256);
        std::set<String> ids; for (auto* q : p.getParameters()) ids.insert (dynamic_cast<RangedAudioParameter*> (q)->getParameterID());
        for (int i = 0; i < (int) presets().size(); ++i)
        {
            p.applyPreset (i);
            for (auto& [id, v] : presets()[(size_t) i].values)
            {
                if (! ids.count (id)) { exact = false; continue; }
                auto* q = p.apvts.getParameter (id);
                if (std::abs (q->convertFrom0to1 (q->getValue()) - v) > 0.002f * jmax (1.0f, std::abs (v))) { exact = false; std::cout << presets()[(size_t) i].name << " " << id << std::endl; }
            }
            if (p.currentPreset() != i) exact = false;
            AudioBuffer<float> b (2, 256); int64 t = 0;
            for (int k = 0; k < 150; ++k) { music (b, t, 48000, 0.4f); p.processBlock (b, midi); for (int n = 0; n < 256; ++n) { const float x = b.getSample (0, n); fin = fin && std::isfinite (x); loud = jmax (loud, std::abs (x)); } }
        }
        check ("alle Presets setzen genau ihre Werte", exact, String (presets().size()) + " Presets");
        check ("alle Presets: Ausgang endlich", fin, "lautester Spitzenwert " + String (Decibels::gainToDecibels (loud), 1) + " dBFS");
    }
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int bs : { 1, 32, 480, 1024 })
        {
            Css2000Processor p; p.setPlayConfigDetails (2, 2, fs, bs); p.prepareToPlay (fs, bs); setBy (p, "bypass", 1); setBy (p, "input", 12);
            AudioBuffer<float> b (2, bs); std::vector<float> in, out; int64 t = 0; const int total = 24000;
            while ((int) in.size() < total) { music (b, t, fs, 0.5f); for (int i = 0; i < bs; ++i) in.push_back (b.getSample (1, i)); p.processBlock (b, midi); for (int i = 0; i < bs; ++i) out.push_back (b.getSample (1, i)); }
            float e = 0; const int l = p.getLatencySamples(); for (int i = 20000; i < total; ++i) e = jmax (e, std::abs (out[(size_t) i] - in[(size_t) (i - l)]));
            if (e != 0.0f || bs == 480) check ("bypass bitgenau bei " + String (fs) + " Hz, Block " + String (bs), e == 0.0f, "Latenz " + String (l) + " Samples");
        }
    {
        Css2000Processor p; p.prepareToPlay (48000, 512); AudioBuffer<float> b (2, 512); double inE = 0, outE = 0; int64 t = 0;
        for (int k = 0; k < 200; ++k) { for (int i = 0; i < 512; ++i, ++t) { const float v = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 1000 * (double) t / 48000); b.setSample (0, i, v); b.setSample (1, i, v); if (k > 50) inE += v * v; } p.processBlock (b, midi); if (k > 50) for (int i = 0; i < 512; ++i) outE += b.getSample (0, i) * b.getSample (0, i); }
        const double d = 10 * std::log10 (outE / inE); check ("Grundstellung pegelneutral bei 1 kHz", std::abs (d) < 0.02, String (d, 4) + " dB");
    }
    {
        Css2000Processor a, b; setBy (a, "lmfF", 777); setBy (a, "ratio", 5); setBy (a, "hpf", 90); a.applyPreset (7); setBy (a, "hfG", -3.3f);
        MemoryBlock m; a.getStateInformation (m); b.setStateInformation (m.getData(), (int) m.getSize()); bool same = a.currentPreset() == b.currentPreset();
        for (int i = 0; i < a.getParameters().size(); ++i) same = same && std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1.0e-4f;
        check ("Speichern und Laden", same); b.setStateInformation ("kaputt", 6); check ("kaputter Speicherstand schadet nicht", true);
    }
    {
        Css2000Processor p; p.setPlayConfigDetails (1, 1, 48000, 64); p.prepareToPlay (48000, 64); p.applyPreset (1); AudioBuffer<float> b (1, 500); int64 t = 0; bool ok = true;
        for (int k = 0; k < 100; ++k) { music (b, t, 48000, 0.4f); p.processBlock (b, midi); for (int i = 0; i < 500; ++i) ok = ok && std::isfinite (b.getSample (0, i)); }
        check ("mono, Block groesser als angekuendigt", ok);
    }
    {
        Css2000Processor p; p.prepareToPlay (48000, 1600); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); auto* e = dynamic_cast<Css2000Editor*> (ed.get());
        for (int i = 0; i < (int) presets().size(); ++i) if (String (presets()[(size_t) i].name) == "Kick Click & Thump") p.applyPreset (i);
        setBy (p, "hpf", 45); AudioBuffer<float> b (2, 1600); int64 t = 0;
        for (int k = 0; k < 92; ++k) { music (b, t, 48000, 0.62f); p.processBlock (b, midi); e->timerCallback(); }
        ed->setSize (FrontPanel::W, FrontPanel::H);
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        check ("Fenster gezeichnet", img.getWidth() == 2 * FrontPanel::W);
        if (argc > 1) { File f = File::getCurrentWorkingDirectory().getChildFile (argv[1]); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o); }
    }
    std::cout << (fails ? "FEHLER: " + String (fails) : String ("alles bestanden")) << std::endl;
    return fails != 0;
}
