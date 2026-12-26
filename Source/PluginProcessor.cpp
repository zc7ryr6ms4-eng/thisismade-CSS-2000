#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

float Scale::at (float p) const
{
    const float x = jlimit (0.0f, 1.0f, p) * (float) (marks.size() - 1);
    const auto i = (size_t) jmin ((int) x, (int) marks.size() - 2);
    const float f = x - (float) i, a = marks[i], b = marks[i + 1];
    return logarithmic ? a * std::pow (b / a, f) : a + f * (b - a);
}

float Scale::position (float v) const
{
    v = jlimit (marks.front(), marks.back(), v);
    size_t i = 0;
    while (i + 2 < marks.size() && v > marks[i + 1]) ++i;
    const float a = marks[i], b = marks[i + 1];
    const float f = logarithmic ? std::log (v / a) / std::log (b / a) : (v - a) / (b - a);
    return ((float) i + f) / (float) (marks.size() - 1);
}

static NormalisableRange<float> rangeOf (Scale s)
{
    return { s.marks.front(), s.marks.back(),
             [s] (float, float, float p) { return s.at (p); },
             [s] (float, float, float v) { return s.position (v); },
             [] (float lo, float hi, float v) { return jlimit (lo, hi, v); } };
}

static String hz (float v) { return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz"; }

static float parseNumber (const String& t)
{
    const float v = t.getFloatValue();
    return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
}

AudioProcessorValueTreeState::ParameterLayout Css2000Processor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto num = [&] (const char* id, const char* name, Scale s, float def, std::function<String (float)> text, std::function<float (const String&)> parse = parseNumber)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, rangeOf (std::move (s)), def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })
                                           .withValueFromStringFunction (parse)));
    };
    auto flag = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto db = [] (float v) { return (v > 0.04f ? "+" : "") + String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB"; };
    auto q  = [] (float v) { return String (v, 2); };
    auto offAt = [] (float off) { return [off] (const String& t) { return t.containsIgnoreCase ("off") ? off : parseNumber (t); }; };
    const Scale gain { { -15, 15 }, false };

    num ("input", "Input", { { -20, 20 }, false }, 0, db);
    num ("hpf", "High Pass", { { css::hpfOff, 30, 60, 120, 200, 350 }, true }, css::hpfOff, [] (float v) { return v <= css::hpfOff + 0.05f ? String ("off") : hz (v); }, offAt (css::hpfOff));
    num ("lpf", "Low Pass", { { 3000, 5000, 8000, 12000, 16000, css::lpfOff }, true }, css::lpfOff, [] (float v) { return v >= css::lpfOff - 50.0f ? String ("off") : hz (v); }, offAt (css::lpfOff));
    flag ("phase", "Phase", false);
    flag ("filterIn", "Filter In", true);

    num ("thresh", "Threshold", { { -40, 0 }, false }, 0, db);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ratio", 1 }, "Ratio", StringArray { "1.5:1", "2:1", "4:1", "6:1", "10:1", "20:1" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "release", 1 }, "Release", StringArray { "50 ms", "100 ms", "300 ms", "600 ms", "1.2 s", "auto" }, 2));
    num ("makeup", "Make-Up", { { 0, 16 }, false }, 0, db);
    flag ("compIn", "Comp In", false);
    flag ("fastAttack", "Fast Attack", false);
    flag ("autoGain", "Auto Gain", false);

    num ("lfG", "LF Gain", gain, 0, db);
    num ("lfF", "LF Freq", { { 30, 60, 100, 200, 300, 450 }, true }, 100, hz);
    num ("lmfG", "LMF Gain", gain, 0, db);
    num ("lmfF", "LMF Freq", { { 200, 400, 600, 1000, 1500, 2500 }, true }, 600, hz);
    num ("lmfQ", "LMF Q", { { 0.5f, 0.75f, 1, 1.5f, 2, 2.5f, 3 }, true }, 1, q);
    num ("hmfG", "HMF Gain", gain, 0, db);
    num ("hmfF", "HMF Freq", { { 600, 1500, 3000, 4500, 6000, 7000 }, true }, 3000, hz);
    num ("hmfQ", "HMF Q", { { 0.5f, 0.75f, 1, 1.5f, 2, 2.5f, 3 }, true }, 1, q);
    num ("hfG", "HF Gain", gain, 0, db);
    num ("hfF", "HF Freq", { { 1500, 3000, 6000, 10000, 14000, 16000 }, true }, 10000, hz);
    flag ("lfBell", "LF Bell", false);
    flag ("hfBell", "HF Bell", false);
    flag ("eqIn", "EQ In", true);
    flag ("eqPre", "EQ Pre Comp", false);

    num ("output", "Output", { { -20, 20 }, false }, 0, db);
    flag ("softClip", "Soft Clip", false);
    flag ("bypass", "Bypass", false);
    return l;
}

Css2000Processor::Css2000Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "THISISMADE_CSS2000", createLayout())
{
    apvts.state.setProperty ("preset", "INIT/Default", nullptr);
}

bool Css2000Processor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && b.getMainInputChannelSet() == out;
}

css::Settings Css2000Processor::readSettings() const
{
    css::Settings s;
    auto on = [this] (const char* id) { return raw (id) > 0.5f; };
    s.input = raw ("input"); s.hpf = raw ("hpf"); s.lpf = raw ("lpf"); s.phase = on ("phase"); s.filterIn = on ("filterIn");
    s.thresh = raw ("thresh"); s.makeup = raw ("makeup"); s.ratio = roundToInt (raw ("ratio")); s.release = roundToInt (raw ("release"));
    s.compIn = on ("compIn"); s.fastAttack = on ("fastAttack"); s.autoGain = on ("autoGain");
    s.lfG = raw ("lfG"); s.lfF = raw ("lfF"); s.lmfG = raw ("lmfG"); s.lmfF = raw ("lmfF"); s.lmfQ = raw ("lmfQ");
    s.hmfG = raw ("hmfG"); s.hmfF = raw ("hmfF"); s.hmfQ = raw ("hmfQ"); s.hfG = raw ("hfG"); s.hfF = raw ("hfF");
    s.lfBell = on ("lfBell"); s.hfBell = on ("hfBell"); s.eqIn = on ("eqIn"); s.eqPre = on ("eqPre");
    s.output = raw ("output"); s.softClip = on ("softClip");
    return s;
}

void Css2000Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int nch = jmax (1, getTotalNumOutputChannels());
    // 2x Oversampling: EQ stimmt bis in die Hoehen, Kompressor und Soft Clip spiegeln weniger
    oversampling = std::make_unique<dsp::Oversampling<float>> ((size_t) nch, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampling->initProcessing ((size_t) samplesPerBlock);
    const int latency = roundToInt (oversampling->getLatencyInSamples());
    setLatencySamples (latency);
    dry.setSize (nch, samplesPerBlock);
    dryDelay.setSize (nch, jmax (1, latency));
    dryDelay.clear();
    delayPos = 0;
    bypassMix = raw ("bypass") > 0.5f ? 1.0f : 0.0f;
    bypassStep = (float) (1.0 / (0.01 * sampleRate));
    currentRate = sampleRate;
    strip.set (readSettings());
    strip.prepare (sampleRate * 2.0);
    strip.set (readSettings());
}

static void raiseTo (std::atomic<float>& a, float v) { if (v > a.load (std::memory_order_relaxed)) a.store (v, std::memory_order_relaxed); }

void Css2000Processor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int nch = jmin (buffer.getNumChannels(), 2, getTotalNumInputChannels());
    const int total = buffer.getNumSamples();
    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);
    if (nch == 0 || total == 0 || oversampling == nullptr || dry.getNumChannels() < nch) return;

    strip.set (readSettings());
    const float target = raw ("bypass") > 0.5f ? 1.0f : 0.0f;
    float gr = 0.0f;

    // Hosts duerfen mehr Samples schicken als angekuendigt: dann in Stuecken rechnen
    for (int start = 0; start < total; start += dry.getNumSamples())
    {
        const int n = jmin (dry.getNumSamples(), total - start);
        const int len = getLatencySamples();
        int pos = delayPos;
        for (int c = 0; c < nch; ++c)        // trockenes Signal, um die Latenz verzoegert
        {
            pos = delayPos;
            const float* in = buffer.getReadPointer (c, start);
            float* out = dry.getWritePointer (c);
            float* ring = dryDelay.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                if (len <= 0) { out[i] = in[i]; continue; }
                out[i] = ring[pos]; ring[pos] = in[i];
                if (++pos >= len) pos = 0;
            }
        }
        delayPos = pos;

        dsp::AudioBlock<float> all (buffer);
        auto block = all.getSubsetChannelBlock (0, (size_t) nch).getSubBlock ((size_t) start, (size_t) n);
        auto up = oversampling->processSamplesUp (block);
        float* p[2] { up.getChannelPointer (0), nch > 1 ? up.getChannelPointer (1) : nullptr };
        strip.process (p, nch, (int) up.getNumSamples());
        oversampling->processSamplesDown (block);

        if (target > 0.0f || bypassMix > 0.0f)
        {
            const float m0 = bypassMix;
            float m = m0;
            for (int c = 0; c < nch; ++c)
            {
                m = m0;
                float* w = buffer.getWritePointer (c, start);
                const float* d = dry.getReadPointer (c);
                for (int i = 0; i < n; ++i)
                {
                    m = target > m ? jmin (target, m + bypassStep) : jmax (target, m - bypassStep);
                    w[i] = m >= 1.0f ? d[i] : w[i] + m * (d[i] - w[i]);
                }
            }
            bypassMix = m;
        }

        gr = jmax (gr, strip.gainReduction());
        for (int c = 0; c < 2; ++c)
        {
            const int s = jmin (c, nch - 1);
            raiseTo (peakIn[c],  bypassMix >= 1.0f ? dry.getMagnitude (s, 0, n) : strip.inPeak (s));
            raiseTo (peakOut[c], buffer.getMagnitude (s, start, n));
        }
    }
    meterGr = bypassMix >= 1.0f ? 0.0f : gr;
}

AudioProcessorEditor* Css2000Processor::createEditor() { return new Css2000Editor (*this); }

void Css2000Processor::applyPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    const auto& preset = presets()[(size_t) index];
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
        {
            if (rp->getParameterID() == "bypass") continue;
            float v = rp->getDefaultValue();
            for (auto& [id, value] : preset.values)
                if (rp->getParameterID() == id) v = rp->convertTo0to1 (value);
            if (std::abs (v - rp->getValue()) < 1.0e-7f) continue;
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (v);
            rp->endChangeGesture();
        }
    apvts.state.setProperty ("preset", String (preset.category) + "/" + preset.name, nullptr);
}

int Css2000Processor::currentPreset() const
{
    const auto name = apvts.state.getProperty ("preset").toString();
    for (size_t i = 0; i < presets().size(); ++i)
        if (name == String (presets()[i].category) + "/" + presets()[i].name) return (int) i;
    return -1;
}

void Css2000Processor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void Css2000Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Css2000Processor(); }
