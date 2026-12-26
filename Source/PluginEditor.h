#pragma once
#include "PluginProcessor.h"

// Farben des thisismade-Designs (CDP-2) und die Knopffarben nach SSL-Vorbild (wie CSEQ-G / CSEQ-B)
namespace pal
{
    const juce::Colour frame { 0xff000000 }, panel { 0xfff3f3f1 }, panelEdge { 0xffd9d9d7 }, dot { 0xffd2d2d0 }, line { 0xffc9c9c7 },
        ink { 0xff1c1c1e }, inkSoft { 0xff4a4a48 }, label { 0xff7c7c7a }, button { 0xfffbfbf9 }, buttonDown { 0xffe9e9e7 }, border { 0xffd3d3d1 },
        orange { 0xfffd6900 }, ledOff { 0xffdacabd }, tickOff { 0xffbdbdbb }, display { 0xff100c0b }, red { 0xffff2014 }, redDim { 0xff8e1713 }, redOff { 0xff2d1a0b };

    struct Cap { juce::Colour face, edge, pointer, point; };
    const Cap capRed   { juce::Colour (0xffc8323a), juce::Colour (0xff9e242b), button, orange };
    const Cap capGrey  { juce::Colour (0xffa6a7a9), juce::Colour (0xff85868a), ink, orange };
    const Cap capDark  { juce::Colour (0xff3a3a3c), juce::Colour (0xff1c1c1e), button, juce::Colour (0xff9a9a98) };
    const Cap capBlue  { juce::Colour (0xff2f7fd0), juce::Colour (0xff2263a6), button, juce::Colour (0xff4a97e6) };
    const Cap capGreen { juce::Colour (0xff3e8f5a), juce::Colour (0xff2d6e44), button, juce::Colour (0xff4fae70) };
    const Cap capPink  { juce::Colour (0xffc2578f), juce::Colour (0xff9c3f70), button, juce::Colour (0xffd56aa2) };
}

namespace fonts
{
    enum class Weight { light, regular, medium };
    juce::Font get (float size, Weight w = Weight::regular);
}

class CssLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CssLookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

class ScaleKnob : public juce::Slider
{
public:
    ScaleKnob (juce::String title, juce::StringArray legends, float radius, float titleGap, const pal::Cap&, bool bipolar);
    void place (float cx, float cy, int width);
    void paint (juce::Graphics&) override;
private:
    juce::String title;
    juce::StringArray legends;
    float r, titleGap;
    const pal::Cap& cap;
    bool bipolar;
};

class LampButton : public juce::ToggleButton
{
public:
    explicit LampButton (juce::String caption, bool pillShape = false);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    juce::String captionText;
    bool pill;
};

class GrMeter : public juce::Component
{
public:
    void setReduction (float db);
    void paint (juce::Graphics&) override;
private:
    float needle = 0.0f;
};

// Pegelanzeige links/rechts, -60 bis 0 dBFS, mit Clip-Lampen (Klick loescht)
class LevelMeter : public juce::Component
{
public:
    explicit LevelMeter (juce::String n) : name (std::move (n)) {}
    void setPeaks (float l, float r);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { clip[0] = clip[1] = false; repaint(); }
private:
    juce::String name;
    float level[2] { -100.0f, -100.0f };
    bool clip[2] { false, false };
};

class CurveView : public juce::Component
{
public:
    void update (const css::Settings&, double sampleRate);
    void paint (juce::Graphics&) override;
private:
    css::Settings s;
    double rate = 96000.0;
    juce::String key;
};

class FrontPanel : public juce::Component
{
public:
    static constexpr int W = 1320, H = 590;
    explicit FrontPanel (Css2000Processor&);
    void paint (juce::Graphics&) override;

    GrMeter gr;
    LevelMeter in { "IN" }, out { "OUT" };
    CurveView curve;
    juce::ComboBox presetBox;

private:
    void knob (const char* id, const char* title, juce::StringArray legends, float cx, float cy, float radius, const pal::Cap&, bool bipolar = false);
    void button (const char* id, const char* caption, juce::Rectangle<int>, bool pill = false);
    Css2000Processor& proc;
    using Vts = juce::AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<ScaleKnob>> knobs;
    std::vector<std::unique_ptr<LampButton>> buttons;
    std::vector<std::unique_ptr<Vts::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<Vts::ButtonAttachment>> buttonAtt;
};

class Css2000Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Css2000Editor (Css2000Processor&);
    ~Css2000Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
private:
    CssLookAndFeel lnf;
    Css2000Processor& proc;
    FrontPanel panel;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Css2000Editor)
};
