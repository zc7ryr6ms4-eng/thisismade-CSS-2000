// thisismade CSS 2000 - Klangteil (ohne JUCE, siehe tests/dsp_test.cpp)
// Input -> Phase -> Filter -> [Kompressor -> EQ | EQ -> Kompressor] -> Output -> Soft Clip
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>

namespace css
{
constexpr double pi = 3.14159265358979323846;
constexpr float hpfOff = 16.0f, lpfOff = 22000.0f;   // Endanschlag = Filter aus
constexpr float ratios[]   { 1.5f, 2.0f, 4.0f, 6.0f, 10.0f, 20.0f };
constexpr float releases[] { 50.0f, 100.0f, 300.0f, 600.0f, 1200.0f, 0.0f };   // ms, letzter = auto

struct Settings
{
    float input = 0, hpf = hpfOff, lpf = lpfOff;
    bool  phase = false, filterIn = true;
    float thresh = 0, makeup = 0;
    int   ratio = 2, release = 2;
    bool  compIn = false, fastAttack = false, autoGain = false;
    float lfG = 0, lfF = 100, lmfG = 0, lmfF = 600, lmfQ = 1, hmfG = 0, hmfF = 3000, hmfQ = 1, hfG = 0, hfF = 10000;
    bool  lfBell = false, hfBell = false, eqIn = true, eqPre = false;
    float output = 0;
    bool  softClip = false;
};

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

// ------------------------------------------------------------ Filter (trapezintegriertes SVF)
struct Coefs
{
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;

    void set (double gg, double kk, double n0, double n1, double n2)
    {
        g = gg; k = kk; m0 = n0; m1 = n1; m2 = n2;
        a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    static double warp (double f, double fs) { return std::tan (pi * std::min (f, fs * 0.49) / fs); }

    void highPass (double f, double fs) { const double k0 = std::sqrt (2.0); set (warp (f, fs), k0, 1, -k0, -1); }
    void lowPass  (double f, double fs) { set (warp (f, fs), std::sqrt (2.0), 0, 0, 1); }
    void bell (double f, double fs, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), kk = 1.0 / (q * A);
        set (warp (f, fs), kk, 1, kk * (A * A - 1), 0);
    }
    void lowShelf (double f, double fs, double db)
    {
        const double A = std::pow (10.0, db / 40.0), kk = std::sqrt (2.0);
        set (warp (f, fs) / std::sqrt (A), kk, 1, kk * (A - 1), A * A - 1);
    }
    void highShelf (double f, double fs, double db)
    {
        const double A = std::pow (10.0, db / 40.0), kk = std::sqrt (2.0);
        set (warp (f, fs) * std::sqrt (A), kk, A * A, kk * (1 - A) * A, 1 - A * A);
    }
    std::complex<double> response (double f, double fs) const
    {
        const std::complex<double> s (0.0, warp (f, fs) / g);
        return m0 + (m1 * s + m2) / (s * s + k * s + 1.0);
    }
};

struct Svf
{
    double z1 = 0, z2 = 0;
    double process (const Coefs& c, double x)
    {
        const double v3 = x - z2, v1 = c.a1 * z1 + c.a2 * v3, v2 = z2 + c.a2 * z1 + c.a3 * v3;
        z1 = 2 * v1 - z1; z2 = 2 * v2 - z2;
        return c.m0 * x + c.m1 * v1 + c.m2 * v2;
    }
};

// Q der Glocken-Stellung von LF und HF
constexpr double edgeBellQ = 0.8;

inline void eqCoefs (const Settings& s, double fs, std::array<Coefs, 4>& c)
{
    if (s.lfBell) c[0].bell (s.lfF, fs, edgeBellQ, s.lfG); else c[0].lowShelf (s.lfF, fs, s.lfG);
    c[1].bell (s.lmfF, fs, s.lmfQ, s.lmfG);
    c[2].bell (s.hmfF, fs, s.hmfQ, s.hmfG);
    if (s.hfBell) c[3].bell (s.hfF, fs, edgeBellQ, s.hfG); else c[3].highShelf (s.hfF, fs, s.hfG);
}

// Frequenzgang von Filtern und EQ in dB (fuer die Kurve im Fenster)
struct Curve
{
    Curve (const Settings& s, double rate) : fs (rate), eq (s.eqIn),
        hp (s.filterIn && s.hpf > hpfOff + 0.05f), lp (s.filterIn && s.lpf < lpfOff - 50.0f)
    {
        eqCoefs (s, fs, c);
        h.highPass (s.hpf, fs); l.lowPass (s.lpf, fs);
    }
    float db (double f) const
    {
        double m = 1.0;
        if (eq) for (auto& x : c) m *= std::abs (x.response (f, fs));
        if (hp) m *= std::abs (h.response (f, fs));
        if (lp) m *= std::abs (l.response (f, fs));
        return (float) (20.0 * std::log10 (std::max (m, 1.0e-6)));
    }
    double fs; bool eq, hp, lp; std::array<Coefs, 4> c; Coefs h, l;
};

// ------------------------------------------------------------ Kennlinie: Absenkung in dB (>= 0), Knie 6 dB
inline float staticReduction (float levelDb, float thresh, float ratio)
{
    constexpr float knee = 6.0f;
    const float over = levelDb - thresh, slope = 1.0f - 1.0f / ratio;
    if (over <= -knee * 0.5f) return 0.0f;
    if (over >= knee * 0.5f)  return slope * over;
    const float x = over + knee * 0.5f;
    return slope * x * x / (2.0f * knee);
}

inline float clipCurve (float x)   // linear bis -6 dBFS, erreicht 0 dBFS nie ganz
{
    const float a = std::abs (x);
    return a <= 0.5f ? x : std::copysign (0.5f + 0.5f * std::tanh ((a - 0.5f) * 2.0f), x);
}

// ------------------------------------------------------------ Kanalzug
class ChannelStrip
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        smooth  = 1.0f - (float) std::exp (-chunk / (0.015 * fs));
        fastC   = 1.0f - (float) std::exp (-1.0 / (0.004 * fs));
        duckInc = (float) (1.0 / (0.004 * fs));
        reset();
    }

    void reset()
    {
        cur = target; active = target; first = true;
        for (auto& ch : state) ch = {};
        peakRel = slowAuto = attEnv = avgGr = 0.0f;
        duck = 1.0f;
        const auto t = mixTargets (target);
        mix = t;
    }

    void set (const Settings& s) { target = s; if (first) { cur = active = s; mix = mixTargets (s); } }
    const Settings& get() const { return target; }

    float gainReduction() const { return grShown; }                  // dB, >= 0
    float inPeak  (int c) const { return inPk[c]; }
    float outPeak (int c) const { return outPk[c]; }

    void process (float* const* d, int nch, int n)
    {
        first = false;
        grShown = 0.0f;
        for (int c = 0; c < 2; ++c) inPk[c] = outPk[c] = 0.0f;
        for (int pos = 0; pos < n; pos += chunk) run (d, nch, pos, std::min (chunk, n - pos));
    }

private:
    static constexpr int chunk = 16;
    struct Mix { float phase, hp, lp, comp, eq, clip; };
    struct State { Svf hp, lp, eq[4]; };

    static Mix mixTargets (const Settings& s)
    {
        return { s.phase ? -1.0f : 1.0f,
                 s.filterIn && s.hpf > hpfOff + 0.05f ? 1.0f : 0.0f,
                 s.filterIn && s.lpf < lpfOff - 50.0f ? 1.0f : 0.0f,
                 s.compIn ? 1.0f : 0.0f, s.eqIn ? 1.0f : 0.0f, s.softClip ? 1.0f : 0.0f };
    }
    void glide (float& v, float t) const { v += smooth * (t - v); if (std::abs (t - v) < 1.0e-5f) v = t; }
    void glideF (float& v, float t) const { v *= std::pow (t / v, smooth); if (std::abs (t / v - 1.0f) < 1.0e-5f) v = t; }

    void run (float* const* d, int nch, int pos, int n)
    {
        // Umschalten von Reihenfolge und Bell/Shelf knackt sonst: kurz aus- und wieder einblenden
        const bool swap = target.eqPre != active.eqPre || target.lfBell != active.lfBell || target.hfBell != active.hfBell;
        if (swap && duck <= 0.0f)
        {
            active.eqPre = target.eqPre; active.lfBell = target.lfBell; active.hfBell = target.hfBell;
            for (auto& ch : state) for (auto& e : ch.eq) e = {};
        }

        const auto& t = target;
        const float oldIn = cur.input, oldOut = cur.output, oldMk = cur.makeup;
        const Mix m0 = mix;
        glide (cur.input, t.input); glide (cur.output, t.output); glide (cur.makeup, t.makeup); glide (cur.thresh, t.thresh);
        glideF (cur.hpf, t.hpf); glideF (cur.lpf, t.lpf);
        glide (cur.lfG, t.lfG); glide (cur.lmfG, t.lmfG); glide (cur.hmfG, t.hmfG); glide (cur.hfG, t.hfG);
        glideF (cur.lfF, t.lfF); glideF (cur.lmfF, t.lmfF); glideF (cur.hmfF, t.hmfF); glideF (cur.hfF, t.hfF);
        glideF (cur.lmfQ, t.lmfQ); glideF (cur.hmfQ, t.hmfQ);
        const Mix mt = mixTargets (t);
        glide (mix.phase, mt.phase); glide (mix.hp, mt.hp); glide (mix.lp, mt.lp);
        glide (mix.comp, mt.comp); glide (mix.eq, mt.eq); glide (mix.clip, mt.clip);

        Settings e = cur;
        e.lfBell = active.lfBell; e.hfBell = active.hfBell;
        e.lfG *= mix.eq; e.lmfG *= mix.eq; e.hmfG *= mix.eq; e.hfG *= mix.eq;   // eq in = Gains auf 0
        std::array<Coefs, 4> eq;
        eqCoefs (e, fs, eq);
        Coefs hp, lp;
        hp.highPass (cur.hpf, fs); lp.lowPass (cur.lpf, fs);

        const float ratio = ratios[std::clamp (t.ratio, 0, 5)];
        const float relMs = releases[std::clamp (t.release, 0, 5)];
        const bool  autoRel = relMs <= 0.0f;
        const float rel  = coef (autoRel ? 80.0f : relMs);
        const float att  = coef (t.fastAttack ? 1.0f : 10.0f);
        const float slowUp = coef (400.0f), slowDn = coef (1200.0f), avgC = coef (1500.0f);

        const float g0 = dbToGain (oldIn) , g1 = dbToGain (cur.input);
        const float o0 = dbToGain (oldOut), o1 = dbToGain (cur.output);
        const float inv = 1.0f / (float) n;

        for (int i = 0; i < n; ++i)
        {
            const float w = (float) (i + 1) * inv;
            const float gi = (g0 + w * (g1 - g0)) * (m0.phase + w * (mix.phase - m0.phase));
            const float go = o0 + w * (o1 - o0);
            const float hm = m0.hp + w * (mix.hp - m0.hp), lm = m0.lp + w * (mix.lp - m0.lp);
            const float cm = m0.comp + w * (mix.comp - m0.comp), clip = m0.clip + w * (mix.clip - m0.clip);
            double x[2] {};

            for (int c = 0; c < nch; ++c)
            {
                float v = d[c][pos + i];
                if (! std::isfinite (v)) v = 0.0f;                 // kaputte Eingangswerte nie in die Filter lassen
                v = std::clamp (v, -100.0f, 100.0f) * gi;
                inPk[c] = std::max (inPk[c], std::abs (v));
                x[c] = v;
                auto& st = state[(size_t) c];
                if (hm > 0.0f) x[c] += hm * (st.hp.process (hp, x[c]) - x[c]); else st.hp = {};
                if (lm > 0.0f) x[c] += lm * (st.lp.process (lp, x[c]) - x[c]); else st.lp = {};
                if (active.eqPre) for (int b = 0; b < 4; ++b) x[c] = st.eq[b].process (eq[(size_t) b], x[c]);
            }

            // Kompressor: gemeinsamer Spitzenwert beider Kanaele, Absenkung in dB geglaettet
            const float pk = (float) std::max (std::abs (x[0]), std::abs (x[1]));
            const float level = 20.0f * std::log10 (std::max (pk, 1.0e-6f));
            const float want = staticReduction (level, cur.thresh, ratio);
            peakRel = std::max (want, peakRel - rel * (peakRel - want));
            float hold = peakRel;
            if (autoRel)
            {   // langsamer Anteil laedt sich bei anhaltender Kompression auf
                slowAuto += (peakRel > slowAuto ? slowUp : slowDn) * (peakRel - slowAuto);
                hold = std::max (peakRel, slowAuto);
            }
            else slowAuto = 0.0f;
            attEnv += (hold > attEnv ? att : fastC) * (hold - attEnv);
            const float gr = attEnv * cm;
            if (level > -60.0f) avgGr += avgC * (gr - avgGr);
            autoMix += fastC * ((t.autoGain ? 1.0f : 0.0f) - autoMix);
            const float mk = oldMk + w * (cur.makeup - oldMk);
            const float cg = dbToGain (mk * cm + avgGr * autoMix - gr);
            grShown = std::max (grShown, gr);

            duck = std::clamp (duck + (swap ? -duckInc : duckInc), 0.0f, 1.0f);

            for (int c = 0; c < nch; ++c)
            {
                x[c] *= cg;
                if (! active.eqPre) for (int b = 0; b < 4; ++b) x[c] = state[(size_t) c].eq[b].process (eq[(size_t) b], x[c]);
                float y = (float) x[c] * go * duck;
                if (clip > 0.0f) y += clip * (clipCurve (y) - y);
                outPk[c] = std::max (outPk[c], std::abs (y));
                d[c][pos + i] = y;
            }
        }
    }

    float coef (float ms) const { return 1.0f - (float) std::exp (-1000.0 / ((double) ms * fs)); }

    double fs = 96000.0;
    Settings target, cur, active;
    Mix mix { 1, 0, 0, 0, 1, 0 };
    std::array<State, 2> state;
    float smooth = 0, fastC = 0, duckInc = 0, duck = 1;
    float peakRel = 0, slowAuto = 0, attEnv = 0, avgGr = 0, autoMix = 0, grShown = 0;
    float inPk[2] {}, outPk[2] {};
    bool first = true;
};
} // namespace css
