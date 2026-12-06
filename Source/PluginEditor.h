#pragma once
#include "PluginProcessor.h"

class SynthEditor : public juce::AudioProcessorEditor
{
public:
    explicit SynthEditor (SynthProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider s;
        juce::Label  l;
        std::unique_ptr<APVTS::SliderAttachment> a;
    };

    SynthProcessor& proc;
    std::array<Knob, 12> knobs;
    juce::ComboBox presetBox, waveBox;
    juce::ToggleButton monoBtn { "MONO" };
    std::unique_ptr<APVTS::ComboBoxAttachment> waveAtt;
    std::unique_ptr<APVTS::ButtonAttachment> monoAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthEditor)
};
