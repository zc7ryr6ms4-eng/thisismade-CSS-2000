#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ChannelStrip.h"

// Skalen der Regler: Werte an den Teilstrichen, dazwischen (halb)logarithmisch bzw. linear
struct Scale
{
    std::vector<float> marks;
    bool logarithmic;
    float at (float p) const;         // 0..1 -> Wert
    float position (float v) const;   // Wert -> 0..1
};

class Css2000Processor : public juce::AudioProcessor
{
public:
    Css2000Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "thisismade CSS 2000"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    css::Settings readSettings() const;
    void applyPreset (int index);
    int  currentPreset() const;       // -1 = unbekannt

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Anzeigen (vom Fenster gelesen)
    std::atomic<float> meterGr { 0.0f };                       // dB
    std::atomic<float> peakIn[2] { 0.0f, 0.0f }, peakOut[2] { 0.0f, 0.0f };   // Spitzen seit dem letzten Lesen, linear
    std::atomic<double> currentRate { 48000.0 };

private:
    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load (std::memory_order_relaxed); }
    css::ChannelStrip strip;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> dry, dryDelay;
    int delayPos = 0;
    float bypassMix = 0.0f, bypassStep = 0.001f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Css2000Processor)
};
