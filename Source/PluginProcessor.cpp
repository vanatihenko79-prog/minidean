#include "PluginProcessor.h"
#include "PluginEditor.h"

// ---------------------------------------------------------------- presets
namespace
{
    const char* kIds[14] = { "wave", "mix", "detune", "sub", "cutoff", "res", "drive",
                             "envamt", "glide", "attack", "decay", "release", "volume", "mono" };

    struct Preset { const char* name; float v[14]; };

    //                       wave mix  det   sub   cutoff res   drive env   glide atk    dec   rel   vol   mono
    const Preset kPresets[] = {
        { "Init",            { 0, .5f, .20f, .30f, 2000, .20f, .30f, .30f, 0.00f, .005f, .50f, .20f, .70f, 0 } },
        { "Screaming Lead",  { 0, .5f, .35f, .00f, 3500, .55f, .70f, .40f, 0.08f, .003f, .60f, .25f, .60f, 1 } },
        { "Distorted Bass",  { 0, .4f, .15f, .80f,  450, .30f, .90f, .50f, 0.03f, .002f, .25f, .12f, .70f, 1 } },
        { "Wall Pad",        { 0, .5f, .60f, .20f, 1800, .15f, .25f, .30f, 0.00f, .900f, 1.5f, 1.5f, .60f, 0 } },
        { "Brass Stab",      { 0, .5f, .30f, .20f,  700, .20f, .50f, .85f, 0.00f, .020f, .35f, .20f, .65f, 0 } },
        { "Siren",           { 1, .5f, .25f, .00f, 5000, .75f, .60f, .20f, 0.35f, .010f, 1.0f, .40f, .55f, 1 } },
    };
    constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
}

juce::StringArray SynthProcessor::presetNames()
{
    juce::StringArray s;
    for (auto& pr : kPresets) s.add (pr.name);
    return s;
}

// ---------------------------------------------------------------- params
juce::AudioProcessorValueTreeState::ParameterLayout SynthProcessor::createLayout()
{
    using namespace juce;
    using NR = NormalisableRange<float>;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto f = [&] (const char* id, const char* name, NR r, float def)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def));
    };

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Wave",
                                                   StringArray { "Saw", "Square", "Tri" }, 0));
    f ("mix",     "Mix",     NR (0.f, 1.f), 0.5f);
    f ("detune",  "Detune",  NR (0.f, 1.f), 0.2f);
    f ("sub",     "Sub",     NR (0.f, 1.f), 0.3f);
    f ("cutoff",  "Cutoff",  NR (40.f, 16000.f, 0.f, 0.3f), 2000.f);
    f ("res",     "Reso",    NR (0.f, 1.f), 0.2f);
    f ("drive",   "Drive",   NR (0.f, 1.f), 0.3f);
    f ("envamt",  "Env",     NR (0.f, 1.f), 0.3f);
    f ("glide",   "Glide",   NR (0.f, 1.f, 0.f, 0.4f), 0.f);
    f ("attack",  "Attack",  NR (0.001f, 2.f, 0.f, 0.3f), 0.005f);
    f ("decay",   "Decay",   NR (0.02f, 3.f, 0.f, 0.4f), 0.5f);
    f ("release", "Release", NR (0.01f, 3.f, 0.f, 0.4f), 0.2f);
    f ("volume",  "Volume",  NR (0.f, 1.f), 0.7f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "mono", 1 }, "Mono", false));
    return l;
}

SynthProcessor::SynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

// ---------------------------------------------------------------- programs
int SynthProcessor::getNumPrograms() { return kNumPresets; }

const juce::String SynthProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, kNumPresets) ? kPresets[i].name : juce::String();
}

void SynthProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
    currentProgram = index;
    for (int i = 0; i < 14; ++i)
        if (auto* prm = apvts.getParameter (kIds[i]))
            prm->setValueNotifyingHost (prm->convertTo0to1 (kPresets[index].v[i]));
}

// ---------------------------------------------------------------- audio
void SynthProcessor::prepareToPlay (double rate, int)
{
    sr = rate;
    for (auto& v : voices)
    {
        v.ampEnv.setSampleRate (rate);
        v.fltEnv.setSampleRate (rate);
        v.ampEnv.reset(); v.fltEnv.reset(); v.filt.reset();
        v.gated = false;
    }
    monoStack.clear();
}

void SynthProcessor::readParams()
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    p.wave   = (int) g ("wave");
    p.mix    = g ("mix");     p.detune = g ("detune"); p.sub    = g ("sub");
    p.cutoff = g ("cutoff");  p.res    = g ("res");    p.drive  = g ("drive");
    p.envAmt = g ("envamt");  p.glide  = g ("glide");  p.attack = g ("attack");
    p.decay  = g ("decay");   p.release = g ("release"); p.vol  = g ("volume");
    p.mono   = g ("mono") > 0.5f;

    const float cents = p.detune * 50.0f;
    det1 = std::exp2 (-0.5f * cents / 1200.0f);
    det2 = std::exp2 ( 0.5f * cents / 1200.0f);
    glideCoef = p.glide < 0.002f ? 1.0f : 1.0f - std::exp (-1.0f / (p.glide * (float) sr));
}

static float mtof (int n) { return 440.0f * std::exp2 (((float) n - 69.0f) / 12.0f); }

void SynthProcessor::noteOn (int note, float velocity)
{
    const float vel = 0.4f + 0.6f * velocity;

    if (p.mono)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);

        const bool legato = v.gated;
        v.note = note; v.target = mtof (note); v.vel = vel;
        if (! v.isActive()) v.freq = v.target;
        if (! legato) { v.ampEnv.noteOn(); v.fltEnv.noteOn(); }
        v.gated = true;
        return;
    }

    Voice* free = nullptr;
    for (auto& v : voices) if (! v.isActive()) { free = &v; break; }
    if (free == nullptr) { free = &voices[(size_t) stealIdx]; stealIdx = (stealIdx + 1) % numVoices; }

    free->note = note; free->target = free->freq = mtof (note); free->vel = vel;
    free->ampEnv.noteOn(); free->fltEnv.noteOn();
    free->gated = true;
}

void SynthProcessor::noteOff (int note)
{
    if (p.mono)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (monoStack.empty())
        {
            v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false;
        }
        else
        {
            v.note = monoStack.back();
            v.target = mtof (v.note);
        }
        return;
    }

    for (auto& v : voices)
        if (v.gated && v.note == note)
        {
            v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false;
        }
}

void SynthProcessor::allOff()
{
    monoStack.clear();
    for (auto& v : voices)
        if (v.gated) { v.ampEnv.noteOff(); v.fltEnv.noteOff(); v.gated = false; }
}

void SynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())                          noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())                    noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) allOff();
}

void SynthProcessor::renderRange (float* out, int start, int end)
{
    for (int i = start; i < end; ++i)
    {
        float sum = 0.0f;
        for (auto& v : voices)
            if (v.isActive())
                sum += v.render (p, (float) sr, glideCoef, det1, det2);

        out[i] = std::tanh (sum * p.vol * 2.0f);
    }
}

void SynthProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buf.clear();
    readParams();

    if (p.mono != lastMono) { allOff(); lastMono = p.mono; }

    for (auto& v : voices)
    {
        v.ampEnv.setParameters ({ p.attack, 0.01f, 1.0f, p.release });
        v.fltEnv.setParameters ({ p.attack, p.decay, 0.0f, p.release });
    }

    const int n = buf.getNumSamples();
    float* out = buf.getWritePointer (0);
    int pos = 0;

    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        renderRange (out, pos, t);
        pos = t;
        handleMidi (meta.getMessage());
    }
    renderRange (out, pos, n);

    for (int ch = 1; ch < buf.getNumChannels(); ++ch)
        buf.copyFrom (ch, 0, out, n);
}

// ---------------------------------------------------------------- state / editor
void SynthProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void SynthProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SynthProcessor::createEditor() { return new SynthEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthProcessor(); }
