#include "PluginEditor.h"

namespace
{
    const juce::Colour kBg     (0xff0e0e0e);
    const juce::Colour kAccent (0xffe03030);
    const juce::Colour kGrey   (0xff9a9a9a);

    struct KnobDef { const char* id; const char* name; };
    const KnobDef kDefs[12] = {
        { "mix", "MIX" }, { "detune", "DETUNE" }, { "sub", "SUB" },
        { "cutoff", "CUTOFF" }, { "res", "RESO" }, { "drive", "DRIVE" },
        { "envamt", "ENV" }, { "glide", "GLIDE" }, { "attack", "ATTACK" },
        { "decay", "DECAY" }, { "release", "RELEASE" }, { "volume", "VOLUME" }
    };
}

SynthEditor::SynthEditor (SynthProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        k.s.setColour (juce::Slider::rotarySliderFillColourId, kAccent);
        k.s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2a2a2a));
        k.s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        k.s.setColour (juce::Slider::textBoxTextColourId, kGrey);
        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.l.setText (kDefs[i].name, juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setColour (juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
        k.a = std::make_unique<APVTS::SliderAttachment> (proc.apvts, kDefs[i].id, k.s);
    }

    presetBox.addItemList (SynthProcessor::presetNames(), 1);
    presetBox.setSelectedItemIndex (juce::jmax (0, proc.getCurrentProgram()), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    waveBox.addItemList ({ "Saw", "Square", "Tri" }, 1);
    addAndMakeVisible (waveBox);
    waveAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "wave", waveBox);

    monoBtn.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    monoBtn.setColour (juce::ToggleButton::tickColourId, kAccent);
    addAndMakeVisible (monoBtn);
    monoAtt = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, "mono", monoBtn);

    setSize (760, 340);
}

void SynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kAccent);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("MINIDEAN", 16, 12, 180, 36, juce::Justification::centredLeft);
}

void SynthEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    auto top = r.removeFromTop (40);
    top.removeFromLeft (190);
    presetBox.setBounds (top.removeFromLeft (200).reduced (0, 6));
    top.removeFromLeft (12);
    waveBox.setBounds (top.removeFromLeft (110).reduced (0, 6));
    top.removeFromLeft (12);
    monoBtn.setBounds (top.removeFromLeft (90));

    r.removeFromTop (8);
    const int cw = r.getWidth() / 6, rh = r.getHeight() / 2;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        juce::Rectangle<int> cell (r.getX() + (int) (i % 6) * cw, r.getY() + (int) (i / 6) * rh, cw, rh);
        knobs[i].l.setBounds (cell.removeFromTop (18));
        knobs[i].s.setBounds (cell.reduced (6));
    }
}
