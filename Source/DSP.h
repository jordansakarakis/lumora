#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

// The sound modules. Each processes one stereo sample at a time so they chain cheaply.
namespace lumora
{
constexpr float twoPi = juce::MathConstants<float>::twoPi;
constexpr float pi = juce::MathConstants<float>::pi;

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
    float hp (float x) { return x - lp (x); }
    void reset() { z = 0.0f; }
};

// Small TPT state-variable filter (bandpass / lowpass outputs).
struct Svf
{
    float g = 0.1f, k = 1.0f, ic1 = 0.0f, ic2 = 0.0f, bp = 0.0f, lpOut = 0.0f;
    void set (float hz, float q, double sr) { g = std::tan (pi * juce::jlimit (10.0f, (float) sr * 0.45f, hz) / (float) sr); k = 1.0f / q; }
    void process (float x)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        bp = v1; lpOut = v2;
    }
};

// ------------------------------------------------------------------ Atmos
// Wind: gusting, slowly sweeping band of air. Rumble: deep sub noise with distant thunder swells.
// Vinyl: crackle, pops and rumble.
class Atmos
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& f : hissLp) f.setCutoff (7000.0f, sr);
        for (auto& f : hissHp) f.setCutoff (300.0f, sr);
        for (auto& f : sub) f.setCutoff (70.0f, sr);
        for (auto& f : thunderLp) f.setCutoff (160.0f, sr);
        for (auto& f : crackleLp) f.setCutoff (4500.0f, sr);
        gustSmooth = std::exp (-twoPi * 0.6f / (float) sr);
        sweepSmooth = std::exp (-twoPi * 0.15f / (float) sr);
        thunderDecay = std::pow (0.001f, 1.0f / (float) (sr * 4.0));
        counter = 0;
    }

    void process (float& l, float& r, float level, int type)
    {
        if (level <= 1.0e-5f) return;
        if (--counter <= 0) update();
        std::array<float, 2> n {};

        if (type == 0) // wind
        {
            gust = gustTarget + (gust - gustTarget) * gustSmooth;
            sweep = sweepTarget + (sweep - sweepTarget) * sweepSmooth;
            for (int c = 0; c < 2; ++c)
            {
                band[(size_t) c].process (rng.bi());
                n[(size_t) c] = band[(size_t) c].bp * (0.35f + gust) * 1.6f;
            }
        }
        else if (type == 1) // rumble
        {
            thunderEnv *= thunderDecay;
            if (thunderAttack > 0) { thunderEnv += (1.0f - thunderEnv) * 0.0002f; --thunderAttack; }
            for (int c = 0; c < 2; ++c)
            {
                const float deep = sub[(size_t) c].lp (rng.bi()) * 9.0f;
                const float roll = thunderLp[(size_t) c].lp (rng.bi()) * 7.0f * thunderEnv;
                n[(size_t) c] = deep + roll;
            }
        }
        else // vinyl
        {
            for (int c = 0; c < 2; ++c)
            {
                float crackle = 0.0f;
                if (rng.uni() < 18.0f / (float) sr)  crackle += rng.bi() * 0.9f;
                if (rng.uni() < 900.0f / (float) sr) crackle += rng.bi() * 0.12f;
                crackle = crackleLp[(size_t) c].lp (crackle) * 2.2f;
                const float w = rng.bi();
                const float hiss = hissLp[(size_t) c].lp (w) - hissHp[(size_t) c].lp (w);
                n[(size_t) c] = crackle + hiss * 0.08f + sub[(size_t) c].lp (rng.bi()) * 1.5f;
            }
        }
        l += n[0] * level;
        r += n[1] * level;
    }

private:
    void update()
    {
        counter = 64;
        if (rng.uni() < 64.0f / (float) sr * 0.7f) gustTarget = 0.15f + 0.85f * rng.uni();
        if (rng.uni() < 64.0f / (float) sr * 0.25f) sweepTarget = rng.uni();
        const float centre = 220.0f * std::pow (5.0f, sweep);   // 220..1100 Hz
        band[0].set (centre, 2.5f, sr);
        band[1].set (centre * 1.13f, 2.5f, sr);
        if (thunderAttack <= 0 && rng.uni() < 64.0f / (float) sr / 7.0f)   // a swell every ~7 s
            thunderAttack = (int) (sr * (0.8 + rng.uni()));
    }

    double sr = 44100.0;
    Rng rng { 12345u };
    std::array<OnePole, 2> hissLp, hissHp, sub, thunderLp, crackleLp;
    std::array<Svf, 2> band;
    float gust = 0.5f, gustTarget = 0.5f, gustSmooth = 0.0f, sweep = 0.3f, sweepTarget = 0.3f, sweepSmooth = 0.0f;
    float thunderEnv = 0.0f, thunderDecay = 0.9999f;
    int thunderAttack = 0, counter = 0;
};

// ------------------------------------------------------------------ Drift
// Modulated delay for slow, seasick pitch drift plus a little random flutter.
class Drift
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
        flutterTarget = {}; flutterVal = {};
        flutterCount = 0;
        flutterSmooth = std::exp (-twoPi * 6.0f / (float) sr);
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
            flutterCount = (int) (sr / 9.0);
            flutterTarget[0] = rng.bi();
            flutterTarget[1] = rng.bi();
        }
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            flutterVal[(size_t) c] = flutterTarget[(size_t) c] + (flutterVal[(size_t) c] - flutterTarget[(size_t) c]) * flutterSmooth;
            const float wow = std::sin (twoPi * phase + (c == 1 ? 0.9f : 0.0f));   // channels drift apart for width
            const float mod = amount * (0.85f * wow + 0.15f * flutterVal[(size_t) c]);
            out[c] = read (c, baseSeconds * sr + mod * depthSeconds * sr);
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
        const int i1 = (int) rp;
        const float f = (float) (rp - i1);
        auto at = [&] (int i) { return buf[(size_t) c][(size_t) (i & (size - 1))]; };
        const float y0 = at (i1 - 1), y1 = at (i1), y2 = at (i1 + 1), y3 = at (i1 + 2);
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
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
    void setTone (float t) { const float hz = 900.0f * std::pow (18.0f, t); for (auto& f : tone) f.setCutoff (juce::jmin (hz, (float) sr * 0.45f), sr); }

    void process (float& l, float& r, float on, float amt, int mode)
    {
        if (on <= 1.0e-4f) return;
        const float pre = 1.0f + amt * 22.0f;
        // Level-match: a signal around -12 dBFS comes out at the same level.
        const float comp = 0.25f / shape (0.25f, pre, amt, mode);
        float in[2] = { l, r }, out[2];
        for (int c = 0; c < 2; ++c)
        {
            const float y = tone[(size_t) c].lp (shape (in[c], pre, amt, mode) * comp);
            out[c] = in[c] + (y - in[c]) * on;
        }
        l = out[0];
        r = out[1];
    }

    static float shape (float in, float pre, float amt, int mode)
    {
        const float x = in * pre;
        if (mode == 0) return std::tanh (x + 0.08f * amt) - std::tanh (0.08f * amt);   // tape
        if (mode == 1) return x > 0.0f ? std::tanh (x) : std::tanh (x * 0.55f) * 1.1f;  // tube
        if (mode == 2) return juce::jlimit (-0.75f, 0.75f, x * 1.6f) / 0.75f * 0.9f;    // fuzz
        return std::sin (std::tanh (x * 0.8f) * 2.3f) * 0.95f;                            // doom: folds peaks back into a growl
    }

private:
    double sr = 44100.0;
    std::array<OnePole, 2> tone;
};

// ------------------------------------------------------------------ Shadow
// A darker twin of the signal: an octave-down layer underneath, plus a ring modulator
// that adds a cold, metallic, slightly out-of-tune edge.
class Shadow
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        window = (int) (sr * 0.07);
        size = juce::nextPowerOfTwo (window * 3);
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        pos = 0; ramp = 0.0f; carrier = 0.0f;
        for (auto& f : subLp) f.setCutoff (1400.0f, sr);
    }

    void process (float& l, float& r, float subAmt, float ringAmt, float ringHz)
    {
        buf[0][(size_t) pos] = l;
        buf[1][(size_t) pos] = r;

        if (subAmt > 1.0e-4f)
        {
            // two crossfaded read taps moving at half speed = one octave down
            ramp += 0.5f / (float) window;
            if (ramp >= 1.0f) ramp -= 1.0f;
            float in[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                float s = 0.0f;
                for (int t = 0; t < 2; ++t)
                {
                    float ph = ramp + (float) t * 0.5f;
                    if (ph >= 1.0f) ph -= 1.0f;
                    const float w = std::sin (pi * ph);
                    s += read (c, 2.0 + ph * window) * w * w;
                }
                in[c] += subLp[(size_t) c].lp (s) * subAmt * 1.3f;
            }
            l = in[0]; r = in[1];
        }

        if (ringAmt > 1.0e-4f)
        {
            carrier += ringHz / (float) sr;
            if (carrier >= 1.0f) carrier -= 1.0f;
            l += (l * std::sin (twoPi * carrier) * 1.4f - l) * ringAmt;
            r += (r * std::sin (twoPi * carrier + 0.5f) * 1.4f - r) * ringAmt;
        }
        pos = (pos + 1) & (size - 1);
    }

private:
    float read (int c, double delay) const
    {
        double rp = (double) pos - delay;
        while (rp < 0) rp += size;
        const int i = (int) rp;
        const float f = (float) (rp - i);
        const float a = buf[(size_t) c][(size_t) (i & (size - 1))], b = buf[(size_t) c][(size_t) ((i + 1) & (size - 1))];
        return a + (b - a) * f;
    }

    double sr = 44100.0;
    int window = 3000, size = 16384, pos = 0;
    std::array<std::vector<float>, 2> buf;
    std::array<OnePole, 2> subLp;
    float ramp = 0.0f, carrier = 0.0f;
};

// ------------------------------------------------------------------ Grains
// Granular cloud: records the incoming audio and plays many short, windowed,
// re-pitched and scattered fragments of it at once. "Haunt" sends some grains
// to a dark harmony (octave down, minor chord tones, tritone).
class Grains
{
public:
    struct Settings
    {
        float sizeMs = 140.0f, density = 16.0f, pitch = 0.0f, spray = 0.3f,
              haunt = 0.3f, reverse = 0.1f, width = 0.7f;
        int harmony = 0;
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

    void writeOnly (float inL, float inR, bool freeze)
    {
        if (freeze) return;
        buf[0][(size_t) writePos] = inL;
        buf[1][(size_t) writePos] = inR;
        writePos = (writePos + 1) & (size - 1);
    }

    void process (float inL, float inR, const Settings& s, float& outL, float& outR)
    {
        writeOnly (inL, inR, s.freeze);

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
            const float wpos = (float) g.age / (float) g.length * (float) (window.size() - 1);
            const int wi = (int) wpos;
            const float w = window[(size_t) wi] + (window[(size_t) juce::jmin (wi + 1, (int) window.size() - 1)] - window[(size_t) wi]) * (wpos - (float) wi);
            const float a = w * g.gain;
            sumL += read (0, g.pos) * a * g.panL;
            sumR += read (1, g.pos) * a * g.panR;
            g.pos += g.step;
            if (++g.age >= g.length) g.active = false;
        }
        const float overlap = s.density * s.sizeMs * 0.001f;
        const float norm = 1.9f / std::sqrt (juce::jmax (1.0f, overlap * 0.5f));
        outL = sumL * norm;
        outR = sumR * norm;
    }

private:
    struct Grain { bool active = false; double pos = 0.0, step = 1.0; int age = 0, length = 1; float gain = 1.0f, panL = 1.0f, panR = 1.0f; };

    float hauntInterval (int harmony)
    {
        static const float minor[] = { -12.0f, 3.0f, 7.0f, -5.0f }, tritone[] = { -12.0f, 6.0f, -6.0f };
        switch (harmony)
        {
            case 1:  return minor[rng.next() % 4];
            case 2:  return tritone[rng.next() % 3];
            case 3:  return 12.0f;
            default: return -12.0f;
        }
    }

    void spawn (const Settings& s)
    {
        for (auto& g : grains)
        {
            if (g.active) continue;
            const float semis = s.pitch + (rng.uni() < s.haunt ? hauntInterval (s.harmony) : 0.0f);
            const double ratio = std::pow (2.0, semis / 12.0);
            const bool rev = rng.uni() < s.reverse;
            g.length = juce::jmax (16, (int) (s.sizeMs * 0.001 * sr * (0.8 + 0.4 * rng.uni())));
            g.step = rev ? -ratio : ratio;
            const double spraySamples = s.spray * rng.uni() * 0.8 * sr;
            // start far enough behind the write head that a fast grain never overtakes it
            const double back = 64.0 + spraySamples + (rev ? 0.0 : g.length * juce::jmax (0.0, ratio - 1.0));
            g.pos = (double) writePos - back;
            g.age = 0;
            const float ang = (s.width * rng.bi() + 1.0f) * pi * 0.25f;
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
        const int i = (int) p;
        const float f = (float) (p - i);
        const float a = buf[(size_t) c][(size_t) (i & (size - 1))], b = buf[(size_t) c][(size_t) ((i + 1) & (size - 1))];
        return a + (b - a) * f;
    }

    double sr = 44100.0, countdown = 0.0;
    int size = 1 << 18, writePos = 0;
    std::array<std::vector<float>, 2> buf;
    std::array<Grain, 96> grains;
    std::array<float, 1024> window {};
    Rng rng { 4242u };
};

// ------------------------------------------------------------------ Abyss
// A long, dark reverb: input diffusion into an 8-line feedback delay network
// with slowly moving delay times and a darkening filter inside the loop.
class Abyss
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const float scale = (float) (sr / 44100.0);
        static const int lens[8] = { 2473, 2767, 3217, 3557, 3907, 4271, 4787, 5309 };   // ~56..120 ms
        static const int ap[4] = { 142, 107, 379, 277 };
        for (size_t i = 0; i < 8; ++i)
        {
            len[i] = (float) lens[i] * scale;
            line[i].assign ((size_t) juce::nextPowerOfTwo ((int) len[i] + 64), 0.0f);
            lfoPhase[i] = (float) i / 8.0f;
            lfoRate[i] = (0.07f + 0.05f * (float) i) / (float) sr;
            damp[i].reset();
        }
        for (size_t c = 0; c < 2; ++c)
            for (size_t i = 0; i < 4; ++i)
            {
                diff[c][i].buf.assign ((size_t) juce::roundToInt ((float) ap[i] * scale * (c ? 1.07f : 1.0f)) + 1, 0.0f);
                diff[c][i].pos = 0;
            }
        linePos = 0;
        for (auto& f : inHp) { f.reset(); f.setCutoff (90.0f, sr); }
        set (8.0f, 0.6f);
    }

    void set (float decaySeconds, float darkness)
    {
        const float cutoff = 9000.0f * std::pow (650.0f / 9000.0f, darkness);
        for (size_t i = 0; i < 8; ++i)
        {
            fb[i] = std::pow (10.0f, -3.0f * len[i] / (decaySeconds * (float) sr));
            damp[i].setCutoff (cutoff, sr);
        }
    }

    void process (float& l, float& r, float amount)
    {
        float inL = inHp[0].hp (l), inR = inHp[1].hp (r);
        for (size_t i = 0; i < 4; ++i) { inL = diff[0][i].process (inL); inR = diff[1][i].process (inR); }

        std::array<float, 8> y {};
        float sum = 0.0f;
        for (size_t i = 0; i < 8; ++i)
        {
            lfoPhase[i] += lfoRate[i];
            if (lfoPhase[i] >= 1.0f) lfoPhase[i] -= 1.0f;
            y[i] = damp[i].lp (readLine (i, len[i] + 12.0f * std::sin (twoPi * lfoPhase[i])));
            sum += y[i];
        }
        sum *= 2.0f / 8.0f;   // Householder mixing: keeps the energy, spreads it across every line
        for (size_t i = 0; i < 8; ++i)
        {
            const float in = (i & 1) ? inR : inL;
            auto& b = line[i];
            b[(size_t) linePos & (b.size() - 1)] = in * 0.5f + fb[i] * (y[i] - sum);
        }
        ++linePos;

        const float wetL = (y[0] - y[2] + y[4] - y[6] + 0.5f * (y[1] + y[5])) * 0.55f;
        const float wetR = (y[1] - y[3] + y[5] - y[7] + 0.5f * (y[2] + y[6])) * 0.55f;
        l = l * (1.0f - amount * 0.45f) + wetL * amount;
        r = r * (1.0f - amount * 0.45f) + wetR * amount;
    }

private:
    struct Allpass
    {
        std::vector<float> buf;
        int pos = 0;
        float process (float x)
        {
            const float d = buf[(size_t) pos];
            const float v = x + 0.62f * d;
            buf[(size_t) pos] = v;
            pos = (pos + 1) % (int) buf.size();
            return d - 0.62f * v;
        }
    };

    float readLine (size_t i, float delay) const
    {
        const auto& b = line[i];
        const size_t mask = b.size() - 1;
        const float rp = (float) linePos - delay;
        const long i0 = (long) std::floor (rp);
        const float f = rp - (float) i0;
        const float a = b[(size_t) i0 & mask], c = b[(size_t) (i0 + 1) & mask];
        return a + (c - a) * f;
    }

    double sr = 44100.0;
    std::array<std::vector<float>, 8> line;
    std::array<float, 8> len {}, fb {}, lfoPhase {}, lfoRate {};
    std::array<OnePole, 8> damp;
    std::array<std::array<Allpass, 4>, 2> diff;
    std::array<OnePole, 2> inHp;
    long linePos = 0;
};
} // namespace lumora
