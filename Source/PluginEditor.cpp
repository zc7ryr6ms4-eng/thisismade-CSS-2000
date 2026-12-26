#include "PluginEditor.h"
#include "BinaryData.h"
#include "Presets.h"

using namespace juce;

Font fonts::get (float size, Weight w)
{
    static Typeface::Ptr light   = Typeface::createSystemTypefaceFor (BinaryData::InterLight_otf,   BinaryData::InterLight_otfSize);
    static Typeface::Ptr regular = Typeface::createSystemTypefaceFor (BinaryData::InterRegular_otf, BinaryData::InterRegular_otfSize);
    static Typeface::Ptr medium  = Typeface::createSystemTypefaceFor (BinaryData::InterMedium_otf,  BinaryData::InterMedium_otfSize);
    return Font (FontOptions (w == Weight::light ? light : (w == Weight::medium ? medium : regular)).withHeight (size));
}
static Font labelFont (float size = 10.5f) { return fonts::get (size, fonts::Weight::medium); }
static Point<float> onCircle (Point<float> c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
static void textAt (Graphics& g, const String& s, Point<float> p, float w = 60.0f, Justification j = Justification::centred)
{
    auto r = Rectangle<float> (w, 14.0f).withCentre (p);
    if (j.testFlags (Justification::left))  r.setX (p.x);
    if (j.testFlags (Justification::right)) r.setX (p.x - w);
    g.drawText (s, r, j, false);
}

// =================================================================== LookAndFeel
CssLookAndFeel::CssLookAndFeel()
{
    setColour (ComboBox::textColourId, pal::ink);
    setColour (PopupMenu::backgroundColourId, pal::button);
    setColour (PopupMenu::textColourId, pal::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, pal::orange);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (BubbleComponent::backgroundColourId, pal::display);
    setColour (BubbleComponent::outlineColourId, pal::display);
    setColour (TooltipWindow::backgroundColourId, pal::display);
    setColour (TooltipWindow::textColourId, pal::red);
    setColour (Label::textColourId, pal::ink);
}
Typeface::Ptr CssLookAndFeel::getTypefaceForFont (const Font& f) { return fonts::get (f.getHeight()).getTypefacePtr(); }
Font CssLookAndFeel::getComboBoxFont (ComboBox&) { return fonts::get (13.5f, fonts::Weight::medium); }
Font CssLookAndFeel::getPopupMenuFont()          { return fonts::get (14.0f); }
void CssLookAndFeel::positionComboBoxText (ComboBox& b, Label& l)
{
    l.setBounds (14, 1, b.getWidth() - 40, b.getHeight() - 2);
    l.setFont (getComboBoxFont (b));
}
void CssLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (pal::button); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (pal::border); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    Path a;
    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    a.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (pal::orange); g.fillPath (a);
}

// =================================================================== Regler
ScaleKnob::ScaleKnob (String t, StringArray l, float radius, float gap, const pal::Cap& c, bool bi)
    : title (std::move (t)), legends (std::move (l)), r (radius), titleGap (gap), cap (c), bipolar (bi)
{
    setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
    setMouseDragSensitivity (220);
    setVelocityModeParameters (1.0, 1, 0.0, true, ModifierKeys::shiftModifier);   // Umschalt = fein
    setPopupDisplayEnabled (true, true, nullptr);
    setMouseCursor (MouseCursor::PointingHandCursor);
}
void ScaleKnob::place (float cx, float cy, int width)
{
    const float top = cy - r - titleGap - 9.0f;
    setBounds (roundToInt (cx - (float) width * 0.5f), roundToInt (top), width, roundToInt (cy + r + 24.0f - top));
}
void ScaleKnob::paint (Graphics& g)
{
    const Point<float> c { (float) getWidth() * 0.5f, r + titleGap + 9.0f };
    g.setColour (pal::label); g.setFont (labelFont());
    textAt (g, title, { c.x, 7.0f }, (float) getWidth());

    const auto rp = getRotaryParameters();
    const float span = rp.endAngleRadians - rp.startAngleRadians;
    const float v = (float) valueToProportionOfLength (getValue());
    const bool small = r < 20.0f;
    const int n = legends.size();
    g.setFont (fonts::get (small ? 9.0f : 10.2f));
    for (int i = 0; i < n; ++i)
    {
        const float p = (float) i / (float) (n - 1), a = rp.startAngleRadians + p * span;
        const bool lit = bipolar ? p >= jmin (0.5f, v) - 1.0e-4f && p <= jmax (0.5f, v) + 1.0e-4f : p <= v + 1.0e-4f;
        g.setColour (lit ? pal::orange : pal::tickOff);
        g.drawLine (Line<float> (onCircle (c, r + 4.5f, a), onCircle (c, r + 9.5f, a)), lit ? 1.8f : 1.2f);
        g.setColour (pal::inkSoft);
        if (legends[i].isNotEmpty()) textAt (g, legends[i], onCircle (c, r + (small ? 17.0f : 20.0f), a), 34.0f);
    }

    g.setColour (Colours::black.withAlpha (0.07f));
    g.fillEllipse (Rectangle<float> (2 * r + 4, 2 * r + 4).withCentre (c.translated (0, 2.5f)));
    g.setColour (cap.face); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c));
    g.setColour (cap.edge); g.drawEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c), 1.0f);
    g.setColour (Colours::white.withAlpha (0.18f)); g.drawEllipse (Rectangle<float> (1.5f * r, 1.5f * r).withCentre (c), 0.8f);
    const float a = rp.startAngleRadians + v * span;
    Path p;
    p.startNewSubPath (onCircle (c, r * 0.42f, a)); p.lineTo (onCircle (c, r * 0.90f, a));
    g.setColour (cap.pointer);
    g.strokePath (p, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

// =================================================================== Taste
LampButton::LampButton (String c, bool p) : captionText (std::move (c)), pill (p)
{
    setClickingTogglesState (true);
    setMouseCursor (MouseCursor::PointingHandCursor);
}
void LampButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (1.5f);
    const float radius = pill ? r.getHeight() * 0.5f : 7.0f;
    g.setColour (Colours::black.withAlpha (0.05f)); g.fillRoundedRectangle (r.translated (0, 1.5f), radius);
    g.setColour (down ? pal::buttonDown : (over ? Colours::white : pal::button)); g.fillRoundedRectangle (r, radius);
    g.setColour (pal::border); g.drawRoundedRectangle (r, radius, 1.0f);
    const auto led = pill ? Rectangle<float> (6, 6).withCentre ({ r.getRight() - 16.0f, r.getCentreY() })
                          : Rectangle<float> (r.getRight() - 13.0f, r.getY() + 7.0f, 6, 6);
    g.setColour (getToggleState() ? pal::orange : pal::ledOff); g.fillRect (led);
    g.setColour (pal::ink); g.setFont (fonts::get (12.6f));
    g.drawText (captionText, pill ? r.withTrimmedRight (14.0f) : r.withTrimmedTop (8.0f), Justification::centred, false);
}

// =================================================================== Anzeigen
static void displayBox (Graphics& g, Rectangle<float> b) { g.setColour (pal::display); g.fillRoundedRectangle (b, 9.0f); }

void GrMeter::setReduction (float db)
{
    const float t = jlimit (0.0f, 22.0f, db), before = needle;
    needle += (t > needle ? 0.42f : 0.14f) * (t - needle);
    if (std::abs (before - needle) > 0.005f) repaint();
}
void GrMeter::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    displayBox (g, b);
    const Point<float> c { b.getCentreX(), b.getHeight() * 1.12f };
    const float r = b.getHeight() * 0.78f;
    auto angle = [] (float d) { return degreesToRadians (-32.0f + 64.0f * std::log10 (1.0f + d) / std::log10 (21.0f)); };
    Path arc, hot;
    arc.addCentredArc (c.x, c.y, r, r, 0, angle (0), angle (20), true);
    hot.addCentredArc (c.x, c.y, r + 2.5f, r + 2.5f, 0, angle (10), angle (20), true);
    g.setColour (pal::redDim); g.strokePath (arc, PathStrokeType (1.2f));
    g.setColour (pal::orange); g.strokePath (hot, PathStrokeType (3.0f));
    g.setFont (labelFont (11.0f));
    for (float d : { 0.0f, 1.0f, 2.0f, 4.0f, 6.0f, 10.0f, 20.0f })
    {
        g.setColour (pal::red); g.drawLine (Line<float> (onCircle (c, r, angle (d)), onCircle (c, r + 7, angle (d))), 1.2f);
        g.setColour (d >= 10 ? pal::orange : pal::red); textAt (g, String ((int) d), onCircle (c, r + 15, angle (d)), 24.0f);
    }
    g.setColour (pal::redDim); g.setFont (labelFont (9.5f));
    textAt (g, "GAIN REDUCTION  dB", { b.getCentreX(), b.getHeight() * 0.65f }, 160.0f);
    Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (getLocalBounds().withTrimmedBottom (24));
    const float a = angle (jmin (needle, 21.0f));
    g.setColour (pal::red.withAlpha (0.25f)); g.drawLine (Line<float> (c, onCircle (c, r + 6, a)), 4.0f);
    g.setColour (Colour (0xffff6359));        g.drawLine (Line<float> (c, onCircle (c, r + 6, a)), 1.5f);
}

void LevelMeter::setPeaks (float l, float r)
{
    const float p[2] { l, r };
    bool changed = false;
    for (int i = 0; i < 2; ++i)
    {
        const float db = Decibels::gainToDecibels (p[i], -100.0f), before = level[i];
        level[i] = jmax (db, level[i] - 0.9f);            // Rueckfall rund 27 dB/s bei 30 Hz
        if (p[i] > 1.0f && ! clip[i]) { clip[i] = true; changed = true; }
        changed = changed || (level[i] > -62.0f || before > -62.0f) && std::abs (before - level[i]) > 0.01f;
    }
    if (changed) repaint();
}
void LevelMeter::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    displayBox (g, b);
    constexpr int n = 24;
    const float top = 24.0f, bottom = b.getHeight() - 24.0f, step = (bottom - top) / (float) n;
    for (int c = 0; c < 2; ++c)
    {
        const float x = 10.0f + 11.0f * (float) c;
        g.setColour (clip[c] ? pal::red : pal::redOff); g.fillRect (x, 11.0f, 9.0f, 6.0f);
        for (int i = 0; i < n; ++i)
        {
            const float db = -60.0f + (float) (i + 1) * 2.5f;
            g.setColour (level[c] >= db - 1.25f ? (db > -9.0f ? pal::orange : pal::red) : pal::redOff);
            g.fillRect (x, bottom - (float) (i + 1) * step + 1.0f, 9.0f, step - 1.6f);
        }
    }
    g.setColour (pal::redDim); g.setFont (labelFont (9.5f));
    for (int d : { 0, 6, 12, 20, 40, 60 })
        textAt (g, String (d), { b.getWidth() - 7.0f, bottom - (float) (60 - d) / 60.0f * (bottom - top) }, 20.0f, Justification::centredRight);
    g.setColour (pal::red); g.setFont (labelFont (11.0f));
    textAt (g, name, { b.getCentreX(), b.getHeight() - 12.0f }, 50.0f);
}

// =================================================================== EQ-Kurve
void CurveView::update (const css::Settings& n, double sampleRate)
{
    String k;
    for (float v : { n.hpf, n.lpf, n.lfG, n.lfF, n.lmfG, n.lmfF, n.lmfQ, n.hmfG, n.hmfF, n.hmfQ, n.hfG, n.hfF, (float) n.filterIn, (float) n.eqIn, (float) n.lfBell, (float) n.hfBell, (float) sampleRate })
        k << v << ' ';
    if (k == key) return;
    key = k; s = n; rate = sampleRate * 2.0;
    repaint();
}
void CurveView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    displayBox (g, b);
    const float x0 = 30.0f, x1 = b.getWidth() - 14.0f, y0 = 16.0f, y1 = b.getHeight() - 40.0f, mid = (y0 + y1) * 0.5f;
    auto fx = [&] (double f) { return x0 + (x1 - x0) * (float) (std::log10 (f / 20.0) / 3.0); };
    auto gy = [&] (float d) { return mid - d * (y1 - y0) / 32.0f; };

    g.setFont (labelFont (9.5f));
    for (int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 })
    {
        g.setColour (pal::redOff); g.fillRect (fx (f) - 0.5f, y0 - 2.0f, 1.0f, y1 - y0 + 4.0f);
        if (f != 200 && f != 2000 && f != 20000) { g.setColour (pal::redDim); textAt (g, f < 1000 ? String (f) : String (f / 1000) + "k", { fx (f), b.getHeight() - 17.0f }); }
    }
    for (int d = -15; d <= 15; d += 5)
    {
        g.setColour (d == 0 ? pal::redDim : pal::redOff); g.fillRect (x0, gy ((float) d) - 0.5f, x1 - x0, 1.0f);
        g.setColour (pal::redDim); textAt (g, (d > 0 ? "+" : "") + String (d), { x0 - 6.0f, gy ((float) d) }, 26.0f, Justification::centredRight);
    }

    const css::Curve c (s, rate);
    Path p;
    for (int i = 0; i <= 300; ++i)
    {
        const double f = 20.0 * std::pow (10.0, i / 100.0);
        const Point<float> q { fx (f), gy (jlimit (-60.0f, 60.0f, c.db (f))) };
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (Rectangle<float> (x0, y0 - 6.0f, x1 - x0, y1 - y0 + 12.0f).toNearestInt());
    g.setColour (pal::red.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (5.0f, PathStrokeType::curved));
    g.setColour (Colour (0xffff4034));        g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved));
    if (s.eqIn)
        for (auto [f, cap] : { std::pair { s.lfF, &pal::capDark }, { s.lmfF, &pal::capBlue }, { s.hmfF, &pal::capGreen }, { s.hfF, &pal::capPink } })
        {
            auto r = Rectangle<float> (8, 8).withCentre ({ fx (f), gy (jlimit (-60.0f, 60.0f, c.db (f))) });
            g.setColour (cap->point); g.fillEllipse (r);
            g.setColour (Colours::white); g.drawEllipse (r, 1.0f);
        }
}

// =================================================================== Front
void FrontPanel::knob (const char* id, const char* title, StringArray legends, float cx, float cy, float radius, const pal::Cap& cap, bool bipolar)
{
    const bool small = radius < 20.0f;
    auto k = std::make_unique<ScaleKnob> (title, std::move (legends), radius, small ? 40.0f : 39.0f, cap, bipolar);
    k->place (cx, cy, small ? 82 : (radius > 27.0f ? 120 : 108));
    k->setTitle (proc.apvts.getParameter (id)->getName (64));
    addAndMakeVisible (*k);
    sliderAtt.push_back (std::make_unique<Vts::SliderAttachment> (proc.apvts, id, *k));
    knobs.push_back (std::move (k));
}
void FrontPanel::button (const char* id, const char* caption, Rectangle<int> r, bool pill)
{
    auto b = std::make_unique<LampButton> (caption, pill);
    b->setBounds (r.expanded (1).withTrimmedBottom (-1));
    b->setTitle (proc.apvts.getParameter (id)->getName (64));
    addAndMakeVisible (*b);
    buttonAtt.push_back (std::make_unique<Vts::ButtonAttachment> (proc.apvts, id, *b));
    buttons.push_back (std::move (b));
}

FrontPanel::FrontPanel (Css2000Processor& p) : proc (p)
{
    const StringArray level { "-20", "", "-10", "", "0", "", "+10", "", "+20" };
    knob ("input", "INPUT dB", level, 92, 156, 29, pal::capRed, true);
    knob ("hpf", "HIGH PASS Hz", { "off", "30", "60", "120", "200", "350" }, 212, 156, 29, pal::capGrey);
    knob ("lpf", "LOW PASS kHz", { "3", "5", "8", "12", "16", "off" }, 332, 156, 29, pal::capGrey);
    knob ("thresh", "THRESHOLD dB", { "-40", "", "-30", "", "-20", "", "-10", "", "0" }, 462, 156, 25, pal::capGrey);
    knob ("ratio", "RATIO", { "1.5", "2", "4", "6", "10", "20" }, 570, 156, 25, pal::capGrey);
    knob ("release", "RELEASE ms", { "50", "100", "300", "600", "1.2s", "auto" }, 678, 156, 25, pal::capGrey);
    knob ("makeup", "MAKE-UP dB", { "0", "", "4", "", "8", "", "12", "", "16" }, 786, 156, 25, pal::capGrey);
    knob ("output", "OUTPUT dB", level, 1248, 156, 25, pal::capGrey, true);

    const StringArray gain { "-15", "", "", "0", "", "", "+15" }, q { "0.5", "", "1", "", "2", "", "3" };
    knob ("lfG", "GAIN dB", gain, 70, 432, 17, pal::capDark, true);
    knob ("lfF", "FREQ Hz", { "30", "60", "100", "200", "300", "450" }, 150, 432, 17, pal::capDark);
    knob ("lmfG", "GAIN dB", gain, 230, 432, 17, pal::capBlue, true);
    knob ("lmfF", "FREQ Hz", { "200", "400", "600", "1k", "1.5k", "2.5k" }, 310, 432, 17, pal::capBlue);
    knob ("lmfQ", "Q", q, 390, 432, 17, pal::capBlue);
    knob ("hmfG", "GAIN dB", gain, 470, 432, 17, pal::capGreen, true);
    knob ("hmfF", "FREQ kHz", { "0.6", "1.5", "3", "4.5", "6", "7" }, 550, 432, 17, pal::capGreen);
    knob ("hmfQ", "Q", q, 630, 432, 17, pal::capGreen);
    knob ("hfG", "GAIN dB", gain, 710, 432, 17, pal::capPink, true);
    knob ("hfF", "FREQ kHz", { "1.5", "3", "6", "10", "14", "16" }, 790, 432, 17, pal::capPink);

    button ("phase", "phase", { 40, 238, 74, 42 });
    button ("filterIn", "filter in", { 124, 238, 74, 42 });
    button ("compIn", "comp in", { 414, 238, 86, 42 });
    button ("fastAttack", "fast attack", { 510, 238, 86, 42 });
    button ("autoGain", "auto gain", { 606, 238, 86, 42 });
    button ("softClip", "soft clip", { 1205, 238, 86, 42 });
    button ("eqIn", "eq in", { 40, 520, 74, 42 });
    button ("lfBell", "LF bell", { 124, 520, 74, 42 });
    button ("hfBell", "HF bell", { 746, 520, 74, 42 });
    button ("eqPre", "eq pre", { 520, 12, 96, 26 }, true);
    button ("bypass", "bypass", { 626, 12, 96, 26 }, true);

    in.setBounds (856, 82, 56, 198);     addAndMakeVisible (in);
    gr.setBounds (920, 82, 206, 198);    addAndMakeVisible (gr);
    out.setBounds (1134, 82, 56, 198);   addAndMakeVisible (out);
    curve.setBounds (856, 338, 446, 224); addAndMakeVisible (curve);

    PopupMenu sub;
    String cat;
    int inCat = 0;
    auto flush = [&] { if (inCat > 0) presetBox.getRootMenu()->addSubMenu (cat, sub); sub.clear(); inCat = 0; };
    for (int i = 0; i < (int) presets().size(); ++i)
    {
        const auto& pr = presets()[(size_t) i];
        if (i == 0) { presetBox.addItem (pr.name, 1); continue; }
        if (cat != pr.category) { flush(); cat = pr.category; }
        sub.addItem (i + 1, pr.name); ++inCat;
    }
    flush();
    presetBox.setJustificationType (Justification::centred);
    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.setTitle ("Preset");
    presetBox.setBounds (1090, 12, 212, 26);
    presetBox.setSelectedId (proc.currentPreset() + 1, dontSendNotification);
    presetBox.onChange = [this] { if (const int id = presetBox.getSelectedId()) proc.applyPreset (id - 1); };
    addAndMakeVisible (presetBox);
    setSize (W, H);
}

void FrontPanel::paint (Graphics& g)
{
    g.fillAll (pal::frame);
    const auto plate = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (pal::panel);     g.fillRoundedRectangle (plate, 18.0f);
    g.setColour (pal::panelEdge); g.drawRoundedRectangle (plate, 18.0f, 1.0f);
    g.setColour (pal::dot);
    for (int y = 64; y < 300; y += 14)
        for (int x = 30; x < 392; x += 14) g.fillEllipse ((float) x - 0.9f, (float) y - 0.9f, 1.8f, 1.8f);

    g.setColour (pal::ink); g.setFont (fonts::get (32.5f, fonts::Weight::light));
    g.drawText ("thisismade", 40, 3, 260, 34, Justification::centredLeft);
    g.setColour (pal::label); g.setFont (fonts::get (11.4f));
    g.drawText ("CSS 2000 / CHANNEL STRIP.", 41, 33, 320, 13, Justification::centredLeft);
    const Rectangle<float> tag (370, 15, 54, 16);
    g.setColour (pal::orange); g.drawRoundedRectangle (tag, 8.0f, 1.0f);
    g.setFont (labelFont (10.2f)); g.drawText ("STEREO", tag, Justification::centred, false);
    g.setColour (pal::label); g.setFont (labelFont());
    textAt (g, "PRESET", { 1080, 25 }, 80, Justification::centredRight);

    g.setColour (pal::line);
    g.fillRect (18, 50, W - 36, 1); g.fillRect (18, 306, W - 36, 1);
    g.fillRect (400, 51, 1, 255);   g.fillRect (842, 51, 1, H - 69);
    g.setColour (pal::label);
    for (auto [x, y, s] : { std::tuple { 40, 67, "01  INPUT / FILTER" }, { 414, 67, "02  COMPRESSOR" }, { 856, 67, "03  METER / OUTPUT" }, { 40, 323, "04  EQUALIZER" }, { 856, 323, "05  EQ CURVE" } })
        textAt (g, s, { (float) x, (float) y }, 200, Justification::centredLeft);

    g.setFont (labelFont (12.4f));
    for (auto [x, s, cap] : { std::tuple { 110, "LF", &pal::capDark }, { 310, "LMF", &pal::capBlue }, { 550, "HMF", &pal::capGreen }, { 750, "HF", &pal::capPink } })
    { g.setColour (cap->face); textAt (g, s, { (float) x, 346 }); }
    g.setColour (Colour (0xffdcdcda));
    for (int x : { 194, 434, 674 }) g.fillRect (x, 340, 1, 160);
}

// =================================================================== Fenster
Css2000Editor::Css2000Editor (Css2000Processor& p) : AudioProcessorEditor (&p), proc (p), panel (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (FrontPanel::W / 2, FrontPanel::H / 2, FrontPanel::W * 2, FrontPanel::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) FrontPanel::W / FrontPanel::H);
    setSize (1188, 531);
    startTimerHz (30);
    timerCallback();
}
Css2000Editor::~Css2000Editor() { setLookAndFeel (nullptr); }
void Css2000Editor::paint (Graphics& g) { g.fillAll (pal::frame); }
void Css2000Editor::resized()
{
    panel.setBounds (0, 0, FrontPanel::W, FrontPanel::H);
    panel.setTransform (AffineTransform::scale ((float) getWidth() / (float) FrontPanel::W));
}
void Css2000Editor::timerCallback()
{
    panel.gr.setReduction (proc.meterGr.load());
    panel.in.setPeaks (proc.peakIn[0].exchange (0.0f), proc.peakIn[1].exchange (0.0f));
    panel.out.setPeaks (proc.peakOut[0].exchange (0.0f), proc.peakOut[1].exchange (0.0f));
    panel.curve.update (proc.readSettings(), proc.currentRate.load());
    const int id = proc.currentPreset() + 1;
    if (panel.presetBox.getSelectedId() != id && ! panel.presetBox.isPopupActive()) panel.presetBox.setSelectedId (id, dontSendNotification);
}
