// Messungen am Klangteil. Rueckgabewert != 0, wenn eine Messung daneben liegt.
#include "../Source/ChannelStrip.h"
#include <cstdio>
#include <functional>
#include <limits>
#include <vector>
using namespace css;
static int fails = 0, count = 0;
static void check (const char* n, double got, double want, double tol)
{
    const bool ok = std::abs (got - want) <= tol; ++count; fails += ! ok;
    std::printf ("%s  %-46s %9.3f  (soll %8.3f +-%.2f)\n", ok ? "ok    " : "FEHLER", n, got, want, tol);
}
static const double FS = 96000;
struct Out { std::vector<float> l, r; float gr; };
static Out run (const Settings& s, double secs, std::function<float (double)> f, double fs = FS)
{
    ChannelStrip c; c.set (s); c.prepare (fs);
    Out o; const int n = (int) (secs * fs); o.l.resize ((size_t) n); o.r.resize ((size_t) n);
    for (int i = 0; i < n; ++i) o.l[(size_t) i] = o.r[(size_t) i] = f (i / fs);
    for (int p = 0; p < n; p += 512) { float* d[2] { &o.l[(size_t) p], &o.r[(size_t) p] }; c.process (d, 2, std::min (512, n - p)); }
    o.gr = c.gainReduction(); return o;
}
static double amp (const std::vector<float>& v, double f, double from = 0.5, double fs = FS)
{
    double a = 0, b = 0; const size_t s = (size_t) (from * (double) v.size()); double n = 0;
    for (size_t i = s; i < v.size(); ++i) { const double p = 2 * pi * f * (double) i / fs; a += v[i] * std::sin (p); b += v[i] * std::cos (p); ++n; }
    return 20 * std::log10 (std::max (2 * std::sqrt (a * a + b * b) / n, 1e-9));
}
static auto sine (double f, double db) { const double g = std::pow (10, db / 20); return [=] (double t) { return (float) (g * std::sin (2 * pi * f * t)); }; }

int main()
{
    { Settings s; double e = 0; auto f = sine (1000, -6); auto o = run (s, 0.5, f);
      for (size_t i = 0; i < o.l.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] - f ((double) i / FS)));
      check ("Grundstellung: Abweichung vom Eingang", e, 0, 1e-5); }
    { Settings s; s.input = 6; check ("Input +6 dB", amp (run (s, 1, sine (1000, -20)).l, 1000), -14, .02);
      s.input = 0; s.output = -10; check ("Output -10 dB", amp (run (s, 1, sine (1000, -20)).l, 1000), -30, .02);
      s.output = 0; s.phase = true; auto f = sine (1000, -20); auto o = run (s, .5, f); double e = 0;
      for (size_t i = 100; i < o.l.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] + f ((double) i / FS)));
      check ("Phase dreht das Signal um", e, 0, 1e-5); }
    { Settings s; s.hpf = 100; check ("High Pass 100 Hz bei 100 Hz", amp (run (s, 2, sine (100, -20)).l, 100), -23.01, .05);
      check ("High Pass 100 Hz bei 50 Hz", amp (run (s, 2, sine (50, -20)).l, 50), -32.3, .1);
      s.filterIn = false; check ("filter in aus", amp (run (s, 2, sine (50, -20)).l, 50), -20, .02); }
    { Settings s; s.lpf = 5000; check ("Low Pass 5 kHz bei 5 kHz", amp (run (s, 1, sine (5000, -20)).l, 5000), -23.01, .05);
      check ("Low Pass 5 kHz bei 10 kHz", amp (run (s, 1, sine (10000, -20)).l, 10000), -32.6, .5); }
    for (double g : { 15.0, 6.0, -6.0, -15.0 })
    { Settings s; s.lmfG = (float) g; check ("LMF Gain bei 600 Hz", amp (run (s, 1, sine (600, -30)).l, 600) + 30, g, .03);
      s = {}; s.hmfG = (float) g; check ("HMF Gain bei 3 kHz", amp (run (s, 1, sine (3000, -30)).l, 3000) + 30, g, .03);
      s = {}; s.lfG = (float) g; check ("LF Shelf bei 10 Hz", amp (run (s, 4, sine (10, -30)).l, 10) + 30, g, .1);
      check ("LF Shelf halbe dB bei 100 Hz", amp (run (s, 2, sine (100, -30)).l, 100) + 30, g / 2, .05);
      s.lfBell = true; check ("LF Bell bei 100 Hz", amp (run (s, 2, sine (100, -30)).l, 100) + 30, g, .05);
      s = {}; s.hfG = (float) g; check ("HF Shelf halbe dB bei 10 kHz", amp (run (s, 1, sine (10000, -30)).l, 10000) + 30, g / 2, .05);
      s.hfBell = true; check ("HF Bell bei 10 kHz", amp (run (s, 1, sine (10000, -30)).l, 10000) + 30, g, .05); }
    { Settings s; s.hpf = 60; s.lfG = 4; s.lmfG = -5; s.lmfQ = 2; s.hmfG = 3; s.hfG = 5; Curve c (s, FS); double e = 0;
      for (double f : { 30., 60., 120., 400., 600., 1000., 3000., 8000., 15000. }) e = std::max (e, std::abs (amp (run (s, 2, sine (f, -30)).l, f) + 30 - c.db (f)));
      check ("EQ-Kurve = gemessener Frequenzgang", e, 0, .05); }
    for (int r = 0; r < 6; ++r)
    { Settings s; s.compIn = true; s.thresh = -30; s.ratio = r; s.release = 4;
      const double a = amp (run (s, 3, sine (1000, -20)).l, 1000), b = amp (run (s, 3, sine (1000, -10)).l, 1000);
      check (("Ratio " + std::to_string (ratios[r]).substr (0, 4) + ":1").c_str(), 10 / (b - a), ratios[r], ratios[r] * .04); }
    { Settings s; s.compIn = true; s.thresh = -20; check ("Unter Threshold unveraendert", amp (run (s, 1, sine (1000, -30)).l, 1000), -30, .01);
      s.makeup = 8; check ("Make-up +8 dB", amp (run (s, 1, sine (1000, -30)).l, 1000), -22, .02);
      s.compIn = false; check ("comp in aus (auch Make-up)", amp (run (s, 1, sine (1000, -10)).l, 1000), -10, .01); }
    { Settings s; s.compIn = true; s.thresh = -30; s.autoGain = true; check ("auto gain gleicht die Absenkung aus", amp (run (s, 12, sine (1000, -10)).l, 1000, .9), -10, .3); }
    for (int r = 0; r < 5; ++r)   // Rueckstellzeit: auf 1/e
    { Settings s; s.compIn = true; s.thresh = -30; s.release = r; ChannelStrip c; c.set (s); c.prepare (FS);
      std::vector<float> b (96); float* d[2] { b.data(), nullptr }; long k = 0; auto fill = [&] (double g) { for (auto& x : b) x = (float) (g * std::sin (2 * pi * 1000 * (double) k++ / FS)); };
      for (int i = 0; i < 1000; ++i) { fill (0.5); c.process (d, 1, 96); } const float g0 = c.gainReduction(); int ms = 0;
      while (c.gainReduction() > g0 / std::exp (1.0f) && ms < 5000) { fill (0.001); c.process (d, 1, 96); ++ms; }
      check ("Release ms", ms, releases[r], releases[r] * .06 + 6); }
    for (int fast = 0; fast < 2; ++fast)
    { Settings s; s.compIn = true; s.thresh = -30; s.fastAttack = fast; ChannelStrip c; c.set (s); c.prepare (FS); float v = 0; int n = 0; float end = staticReduction (-6.0206f, -30, 4);
      while (v < end * (1 - std::exp (-1.0f)) && n < 9600) { float x[1] { 0.5f }; float* d[2] { x, nullptr }; c.process (d, 1, 1); v = c.gainReduction(); ++n; }
      check (fast ? "Attack fast ms" : "Attack normal ms", n / 96.0, fast ? 1 : 10, fast ? .1 : .5); }
    { Settings s; s.softClip = true; auto o = run (s, .5, sine (1000, 12)); float p = 0; for (float x : o.l) p = std::max (p, std::abs (x));
      check ("Soft Clip bleibt unter 0 dBFS", p, .99, .0101); check ("Soft Clip sauber bei -12 dBFS", amp (run (s, .5, sine (1000, -12)).l, 1000), -12, .01); }
    { Settings s; s.compIn = true; s.thresh = -30; s.hpf = 80; s.lfG = 6; ChannelStrip c; c.set (s); c.prepare (FS);
      std::vector<float> b (512, std::numeric_limits<float>::quiet_NaN()); b[3] = std::numeric_limits<float>::infinity(); b[9] = 1e30f; float* d[2] { b.data(), nullptr }; c.process (d, 1, 512);
      bool fin = true; for (float x : b) fin = fin && std::isfinite (x); check ("NaN/Inf am Eingang: Ausgang endlich", fin, 1, 0);
      for (int i = 0; i < 2000; ++i) { std::fill (b.begin(), b.end(), 0.0f); c.process (d, 1, 512); } double e = 0; for (float x : b) e = std::max (e, (double) std::abs (x)); check ("... und klingt aus", e, 0, 1e-6); }
    { double worst = 0; Settings s; s.compIn = true; s.thresh = -20; ChannelStrip c; c.set (s); c.prepare (FS); unsigned r = 1; auto rnd = [&] { r = r * 1664525u + 1013904223u; return (float) (r >> 8) / 16777216.0f; };
      std::vector<float> b (333); float* d[2] { b.data(), nullptr }; long k = 0;
      for (int i = 0; i < 4000; ++i) { if (i % 7 == 0) { s.lfG = rnd() * 30 - 15; s.lfF = 30 + 420 * rnd(); s.hfG = rnd() * 30 - 15; s.hpf = 16 + 330 * rnd(); s.lpf = 3000 + 19000 * rnd(); s.lmfQ = .5f + 2.5f * rnd(); s.eqPre = rnd() > .5f; s.lfBell = rnd() > .5f; s.eqIn = rnd() > .5f; s.phase = rnd() > .5f; s.compIn = rnd() > .5f; c.set (s); }
        for (auto& x : b) x = (float) (.25 * std::sin (2 * pi * 200 * (double) k++ / FS)); c.process (d, 1, 333); for (float x : b) { if (! std::isfinite (x)) worst = 1e9; worst = std::max (worst, (double) std::abs (x)); } }
      check ("Wildes Drehen: Spitze begrenzt", worst, 1, 1.5); }
    std::printf ("\n%d Messungen, %d Fehler\n", count, fails);
    return fails != 0;
}
