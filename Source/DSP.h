#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <vector>

// The sound modules. Each processes one stereo sample at a time so they chain cheaply.
namespace lumora
{
constexpr float twoPi = juce::MathConstants<float>::twoPi;

struct Rng
{
    uint32_t s = 0x9e3779b9u;
    explicit Rng (uint32_t seed = 0x9e3779b9u) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bi()  { return uni() * 2.0f - 1.0f; }                            // -1..1
};

struct OnePole
{
    float z = 0.0f, a = 0.0f;
    void setCutoff (float hz, double sr) { a = std::exp (-twoPi * hz / (float) sr); }
    float lp (float x) { z = x + (z - x) * a; return z; }
    void reset() { z = 0.0f; }
};

// ------------------------------------------------------------------ Noise
// Vinyl: crackle, pops and rumble. Tape: filtered hiss with a slow flutter in level.
class Noise
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& f : hissLp) f.setCutoff (7000.0f, sr);
        for (auto& f : hissHp) f.setCutoff (300.0f, sr);
        for (auto& f : rumble) f.setCutoff (40.0f, sr);
        for (auto& f : crackleLp) f.setCutoff (4500.0f, sr);
        levelLfo = 0.0f;
    }

    void process (float& l, float& r, float level, int type)
    {
        if (level <= 1.0e-5f) return;
        std::array<float, 2> n {};
        levelLfo += 0.37f / (float) sr;
        if (levelLfo > 1.0f) levelLfo -= 1.0f;

        for (int c = 0; c < 2; ++c)
        {
            float w = rng.bi();
            if (type == 0) // vinyl
            {
                float crackle = 0.0f;
                if (rng.uni() < 18.0f / (float) sr)  crackle += rng.bi() * 0.9f;           // pops
                if (rng.uni() < 900.0f / (float) sr) crackle += rng.bi() * 0.12f;          // fine dust
                crackle = crackleLp[c].lp (crackle) * 2.2f;
                float hiss = hissLp[c].lp (w) - hissHp[c].lp (w);
                float rum = rumble[c].lp (rng.bi()) * 6.0f;
                n[(size_t) c] = crackle + hiss * 0.08f + rum * 0.25f;
            }
            else // tape
            {
                float hiss = hissLp[c].lp (w) - hissHp[c].lp (w);
                float flutter = 0.8f + 0.2f * std::sin (twoPi * levelLfo + (float) c);
                n[(size_t) c] = hiss * 0.45f * flutter + rumble[c].lp (rng.bi()) * 0.6f;
            }
        }
        l += n[0] * level;
        r += n[1] * level;
    }

private:
    double sr = 44100.0;
    Rng rng { 12345u };
    std::array<OnePole, 2> hissLp, hissHp, rumble, crackleLp;
    float levelLfo = 0.0f;
};

// ------------------------------------------------------------------ Wobble
// Modulated delay for wow (slow pitch drift) and flutter (fast random jitter), like a worn tape.
class Wobble
{
public:
    static constexpr double baseSeconds = 0.0045;
    static constexpr double depthSeconds = 0.0038;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = juce::nextPowerOfTwo ((int) (sr * 0.05) + 8);
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        pos = 0; phase = 0.0f;
        flutterTarget = { 0.0f, 0.0f }; flutterVal = { 0.0f, 0.0f };
        flutterCount = 0;
        flutterSmooth = std::exp (-twoPi * 9.0f / (float) sr);
    }

    int latencySamples() const { return (int) std::round (baseSeconds * sr); }

    void process (float& l, float& r, float amount, float rateHz)
    {
        buf[0][(size_t) pos] = l;
        buf[1][(size_t) pos] = r;

        phase += rateHz / (float) sr;
        if (phase >= 1.0f) phase -= 1.0f;

        if (--flutterCount <= 0)
        {
            flutterCount = (int) (sr / 14.0);
            flutterTarget[0] = rng.bi();
            flutterTarget[1] = rng.bi();
        }

        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            flutterVal[(size_t) c] = flutterTarget[(size_t) c] + (flutterVal[(size_t) c] - flutterTarget[(size_t) c]) * flutterSmooth;
            float wow = std::sin (twoPi * phase + (c == 1 ? 0.35f : 0.0f));
            float mod = amount * (0.8f * wow + 0.2f * flutterVal[(size_t) c]);
            double d = baseSeconds * sr + mod * depthSeconds * sr;
            out[c] = read (c, d);
        }
        l = out[0];
        r = out[1];
        pos = (pos + 1) & (size - 1);
    }

private:
    float read (int c, double delay) const
    {
        double rp = (double) pos - delay;
        while (rp < 0) rp += size;
        int i1 = (int) rp;
        float f = (float) (rp - i1);
        auto at = [&] (int i) { return buf[(size_t) c][(size_t) (i & (size - 1))]; };
        float y0 = at (i1 - 1), y1 = at (i1), y2 = at (i1 + 1), y3 = at (i1 + 2);
        // 4-point Hermite interpolation
        float c0 = y1, c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }

    double sr = 44100.0;
    int size = 4096, pos = 0;
    std::array<std::vector<float>, 2> buf;
    float phase = 0.0f, flutterSmooth = 0.0f;
    std::array<float, 2> flutterTarget {}, flutterVal {};
    int flutterCount = 0;
    Rng rng { 777u };
};

// ------------------------------------------------------------------ Drive
class Drive
{
public:
    void prepare (double sampleRate) { sr = sampleRate; for (auto& f : tone) f.reset(); }
    void setTone (float t) { float hz = 1200.0f * std::pow (16.0f, t); for (auto& f : tone) f.setCutoff (juce::jmin (hz, (float) sr * 0.45f), sr); }

    // on: 0..1 crossfade amount, amt: 0..1 intensity
    void process (float& l, float& r, float on, float amt, int mode)
    {
        if (on <= 1.0e-4f) return;
        const float pre = 1.0f + amt * 22.0f;
        // Level-match: a signal at about -12 dBFS comes out at the same level,
        // quieter parts get lifted and peaks get squashed, like real saturation.
        const float comp = 0.25f / shape (0.25f, pre, amt, mode);
        float in[2] = { l, r };
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            float y = tone[(size_t) c].lp (shape (in[c], pre, amt, mode) * comp);
            out[c] = in[c] + (y - in[c]) * on;
        }
        l = out[0];
        r = out[1];
    }

private:
    static float shape (float in, float pre, float amt, int mode)
    {
        const float x = in * pre;
        if (mode == 0) return std::tanh (x + 0.08f * amt) - std::tanh (0.08f * amt);       // tape: soft, a little asymmetric
        if (mode == 1) return x > 0.0f ? std::tanh (x) : std::tanh (x * 0.55f) * 1.1f;      // tube: warm even harmonics
        return juce::jlimit (-0.75f, 0.75f, x * 1.6f) / 0.75f * 0.9f;                      // fuzz: hard clip
    }

private:
    double sr = 44100.0;
    std::array<OnePole, 2> tone;
};

// ------------------------------------------------------------------ Crush
class Crush
{
public:
    void prepare (double sampleRate) { sr = sampleRate; phase = 1.0f; held = { 0.0f, 0.0f }; }

    void process (float& l, float& r, float mix, float bits, float rateHz)
    {
        if (mix <= 1.0e-4f) return;
        phase += juce::jmin (1.0f, rateHz / (float) sr);
        float steps = std::pow (2.0f, bits - 1.0f);
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            held[0] = std::round (l * steps) / steps;
            held[1] = std::round (r * steps) / steps;
        }
        l += (held[0] - l) * mix;
        r += (held[1] - r) * mix;
    }

private:
    double sr = 44100.0;
    float phase = 1.0f;
    std::array<float, 2> held {};
};

// ------------------------------------------------------------------ Grains
// Granular cloud: records the incoming audio and plays many short, windowed,
// re-pitched and scattered fragments of it at once.
class Grains
{
public:
    struct Settings
    {
        float sizeMs = 140.0f, density = 16.0f, pitch = 0.0f, spray = 0.3f,
              shimmer = 0.2f, reverse = 0.1f, width = 0.7f;
        bool freeze = false;
    };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = juce::nextPowerOfTwo ((int) (sr * 4.0));
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        writePos = 0;
        for (auto& g : grains) g.active = false;
        countdown = 0.0;
        for (size_t i = 0; i < window.size(); ++i)
            window[i] = 0.5f - 0.5f * std::cos (twoPi * (float) i / (float) (window.size() - 1));
    }

    void reset() { for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f); for (auto& g : grains) g.active = false; }

    // Keeps recording while the module is off, so the cloud is ready the moment it is switched on.
    void writeOnly (float inL, float inR, bool freeze)
    {
        if (freeze) return;
        buf[0][(size_t) writePos] = inL;
        buf[1][(size_t) writePos] = inR;
        writePos = (writePos + 1) & (size - 1);
    }

    // Returns the grain cloud for this sample (does not mix it in).
    void process (float inL, float inR, const Settings& s, float& outL, float& outR)
    {
        if (! s.freeze)
        {
            buf[0][(size_t) writePos] = inL;
            buf[1][(size_t) writePos] = inR;
            writePos = (writePos + 1) & (size - 1);
        }

        countdown -= 1.0;
        if (countdown <= 0.0)
        {
            spawn (s);
            countdown = sr / juce::jmax (0.5f, s.density) * (0.6 + 0.8 * rng.uni());
        }

        float sumL = 0.0f, sumR = 0.0f;
        for (auto& g : grains)
        {
            if (! g.active) continue;
            float t = (float) g.age / (float) g.length;
            float wpos = t * (float) (window.size() - 1);
            int wi = (int) wpos;
            float w = window[(size_t) wi] + (window[(size_t) juce::jmin (wi + 1, (int) window.size() - 1)] - window[(size_t) wi]) * (wpos - (float) wi);
            float a = w * g.gain;
            sumL += read (0, g.pos) * a * g.panL;
            sumR += read (1, g.pos) * a * g.panR;
            g.pos += g.step;
            if (++g.age >= g.length) g.active = false;
        }
        float overlap = s.density * s.sizeMs * 0.001f;
        float norm = 1.9f / std::sqrt (juce::jmax (1.0f, overlap * 0.5f));
        outL = sumL * norm;
        outR = sumR * norm;
    }

private:
    struct Grain { bool active = false; double pos = 0.0, step = 1.0; int age = 0, length = 1; float gain = 1.0f, panL = 1.0f, panR = 1.0f; };

    void spawn (const Settings& s)
    {
        for (auto& g : grains)
        {
            if (g.active) continue;
            float semis = s.pitch + (rng.uni() < s.shimmer ? 12.0f : 0.0f);
            double ratio = std::pow (2.0, semis / 12.0);
            bool rev = rng.uni() < s.reverse;
            g.length = juce::jmax (16, (int) (s.sizeMs * 0.001 * sr * (0.8 + 0.4 * rng.uni())));
            g.step = rev ? -ratio : ratio;
            double spraySamples = s.spray * rng.uni() * 0.8 * sr;
            // Start far enough behind the write head that a fast (pitched-up) grain never overtakes it.
            double back = 64.0 + spraySamples + (rev ? 0.0 : g.length * juce::jmax (0.0, ratio - 1.0));
            g.pos = (double) writePos - back;
            g.age = 0;
            float pan = s.width * rng.bi();
            float ang = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            g.panL = std::cos (ang) * 1.4142f;
            g.panR = std::sin (ang) * 1.4142f;
            g.gain = 0.8f + 0.2f * rng.uni();
            g.active = true;
            return;
        }
    }

    float read (int c, double p) const
    {
        while (p < 0) p += size;
        int i = (int) p;
        float f = (float) (p - i);
        float a = buf[(size_t) c][(size_t) (i & (size - 1))];
        float b = buf[(size_t) c][(size_t) ((i + 1) & (size - 1))];
        return a + (b - a) * f;
    }

    double sr = 44100.0, countdown = 0.0;
    int size = 1 << 18, writePos = 0;
    std::array<std::vector<float>, 2> buf;
    std::array<Grain, 96> grains;
    std::array<float, 1024> window {};
    Rng rng { 4242u };
};
} // namespace lumora
