#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>

struct SynthParams
{
    int   wave = 0;               // 0 saw, 1 square, 2 triangle
    float mix = 0.5f, detune = 0.2f, sub = 0.3f;
    float cutoff = 2000.f, res = 0.2f, drive = 0.3f, envAmt = 0.3f;
    float glide = 0.f, attack = 0.005f, decay = 0.5f, release = 0.2f, vol = 0.7f;
    bool  mono = false;
};

// 4-pole Moog-style ladder (Stilson/Smith variant), fc is 0..1 relative to Nyquist
struct Ladder
{
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0;
    void reset() { b0 = b1 = b2 = b3 = b4 = 0; }

    float process (float in, float fc, float res)
    {
        float q = 1.0f - fc;
        const float p = fc + 0.8f * fc * q;
        const float f = p + p - 1.0f;
        q = res * (1.0f + 0.5f * q * (1.0f - q + 5.6f * q * q));

        in -= q * b4;
        float t1 = b1; b1 = (in + b0) * p - b1 * f;
        float t2 = b2; b2 = (b1 + t1) * p - b2 * f;
        t1 = b3;       b3 = (b2 + t2) * p - b3 * f;
        b4 = (b3 + t1) * p - b4 * f;
        b4 = b4 - b4 * b4 * b4 * 0.166667f;
        b0 = in;
        return b4;
    }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt;           return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float oscSample (int wave, float& ph, float inc)
{
    float out;
    if (wave == 0)
    {
        out = 2.0f * ph - 1.0f;
        out -= polyBlep (ph, inc);
    }
    else if (wave == 1)
    {
        out = ph < 0.5f ? 1.0f : -1.0f;
        out += polyBlep (ph, inc);
        float ph2 = ph + 0.5f; if (ph2 >= 1.0f) ph2 -= 1.0f;
        out -= polyBlep (ph2, inc);
    }
    else
    {
        out = 4.0f * std::abs (ph - 0.5f) - 1.0f;
    }
    ph += inc;
    if (ph >= 1.0f) ph -= 1.0f;
    return out;
}

struct Voice
{
    juce::ADSR ampEnv, fltEnv;
    Ladder filt;
    int   note = -1;
    bool  gated = false;
    float freq = 440.f, target = 440.f, vel = 1.f;
    float ph1 = 0.f, ph2 = 0.3f, phs = 0.f;

    bool isActive() const { return ampEnv.isActive(); }

    float render (const SynthParams& p, float sr, float glideCoef, float det1, float det2)
    {
        freq += (target - freq) * glideCoef;

        const float a  = ampEnv.getNextSample();
        const float fe = fltEnv.getNextSample();
        const float inv = 1.0f / sr;

        const float i1 = juce::jmin (0.45f, freq * det1 * inv);
        const float i2 = juce::jmin (0.45f, freq * det2 * inv);
        const float o1 = oscSample (p.wave, ph1, i1);
        const float o2 = oscSample (p.wave, ph2, i2);

        phs += 0.5f * freq * inv;
        if (phs >= 1.0f) phs -= 1.0f;
        const float sub = std::sin (juce::MathConstants<float>::twoPi * phs);

        const float g1 = juce::jmin (1.0f, 2.0f * (1.0f - p.mix));
        const float g2 = juce::jmin (1.0f, 2.0f * p.mix);

        float s = 0.4f * (o1 * g1 + o2 * g2 + p.sub * sub);
        s = std::tanh (s * (1.0f + p.drive * 8.0f));

        const float fcHz = p.cutoff * std::exp2 (p.envAmt * fe * 5.0f);
        const float fc = juce::jlimit (0.0005f, 0.92f, fcHz / (0.5f * sr));
        s = filt.process (s, fc, p.res);

        return s * a * vel;
    }
};
