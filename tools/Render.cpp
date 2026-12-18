// Offline test tool: renders a 16-bit stereo WAV through every factory preset
// and reports levels, so presets can be checked without a DAW.
// Usage: LumoraRender input.wav output_folder
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/PluginProcessor.h"
#include <cstdio>
#include <fstream>
#include <vector>

static bool readWav16 (const char* path, std::vector<float>& L, std::vector<float>& R, int& sr)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) return false;
    std::vector<char> d ((std::istreambuf_iterator<char> (f)), {});
    auto u16 = [&] (size_t o) { return (int) (unsigned char) d[o] | ((int) (unsigned char) d[o + 1] << 8); };
    auto u32 = [&] (size_t o) { return (uint32_t) u16 (o) | ((uint32_t) u16 (o + 2) << 16); };
    size_t pos = 12; int ch = 2;
    while (pos + 8 <= d.size())
    {
        std::string id (d.begin() + (long) pos, d.begin() + (long) pos + 4);
        uint32_t size = u32 (pos + 4);
        if (id == "fmt ") { ch = u16 (pos + 10); sr = (int) u32 (pos + 12); }
        if (id == "data")
        {
            size_t n = size / (size_t) (2 * ch);
            L.resize (n); R.resize (n);
            for (size_t i = 0; i < n; ++i)
            {
                auto s = [&] (int c) { return (float) (int16_t) u16 (pos + 8 + (i * (size_t) ch + (size_t) c) * 2) / 32768.0f; };
                L[i] = s (0); R[i] = s (ch > 1 ? 1 : 0);
            }
            return true;
        }
        pos += 8 + size + (size & 1);
    }
    return false;
}

static void writeWav16 (const juce::File& file, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    juce::MemoryOutputStream m;
    const uint32_t n = (uint32_t) L.size(), bytes = n * 4;
    m.write ("RIFF", 4); m.writeInt ((int) (36 + bytes)); m.write ("WAVEfmt ", 8);
    m.writeInt (16); m.writeShort (1); m.writeShort (2); m.writeInt (sr); m.writeInt (sr * 4); m.writeShort (4); m.writeShort (16);
    m.write ("data", 4); m.writeInt ((int) bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] })
            m.writeShort ((short) juce::jlimit (-32767, 32767, (int) std::lround (v * 32767.0f)));
    file.replaceWithData (m.getData(), m.getDataSize());
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("usage: LumoraRender input.wav outdir"); return 1; }
    juce::ScopedJuceInitialiser_GUI init;
    std::vector<float> inL, inR; int sr = 44100;
    if (! readWav16 (argv[1], inL, inR, sr)) { std::puts ("could not read input"); return 1; }
    const size_t tail = (size_t) sr * 3;
    inL.resize (inL.size() + tail, 0.0f); inR.resize (inR.size() + tail, 0.0f);
    juce::File outDir (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    outDir.createDirectory();

    LumoraProcessor probe;
    for (int prog = 0; prog < probe.getNumPrograms(); ++prog)
    {
        LumoraProcessor proc;
        proc.setCurrentProgram (prog);
        const int block = 512;
        proc.setPlayConfigDetails (2, 2, sr, block);
        proc.prepareToPlay (sr, block);
        std::vector<float> oL (inL.size()), oR (inR.size());
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        double sumSq = 0; float peak = 0; bool bad = false;
        for (size_t start = 0; start < inL.size(); start += block)
        {
            const int n = (int) std::min ((size_t) block, inL.size() - start);
            buf.setSize (2, n, false, false, true);
            for (int i = 0; i < n; ++i) { buf.setSample (0, i, inL[start + (size_t) i]); buf.setSample (1, i, inR[start + (size_t) i]); }
            proc.processBlock (buf, midi);
            for (int i = 0; i < n; ++i)
            {
                float l = buf.getSample (0, i), r = buf.getSample (1, i);
                if (! std::isfinite (l) || ! std::isfinite (r)) bad = true;
                oL[start + (size_t) i] = l; oR[start + (size_t) i] = r;
                sumSq += (double) l * l + (double) r * r;
                peak = std::max ({ peak, std::abs (l), std::abs (r) });
            }
        }
        const double rms = std::sqrt (sumSq / (2.0 * (double) oL.size()));
        auto name = proc.getProgramName (prog);
        writeWav16 (outDir.getChildFile (juce::String (prog).paddedLeft ('0', 2) + "_" + name.replace (" ", "_") + ".wav"), oL, oR, sr);
        std::printf ("%-16s peak %6.2f dBFS  rms %6.2f dBFS  latency %d%s\n", name.toRawUTF8(),
                     juce::Decibels::gainToDecibels (peak), juce::Decibels::gainToDecibels ((float) rms), proc.getLatencySamples(), bad ? "  NaN!" : "");
    }
    return 0;
}
