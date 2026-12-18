# Lumora

**Color + clouds for any melody.** Lumora is a multi-effect plugin (VST3 and AU) in the spirit of RC-20 and Portal. Drop it on a melody and turn up the vibe.

| Module | What it does |
|---|---|
| Noise | Vinyl crackle and rumble, or tape hiss |
| Wobble | Wow and flutter from a worn tape or record |
| Drive | Tape, Tube or Fuzz saturation with a tone control, level-matched |
| Crush | Bit depth and sample-rate reduction |
| Grains | Granular cloud: size, density, pitch, spray, shimmer (+12 st), reverse, width, and Freeze |
| Space | Reverb |
| Tone | Low cut and high cut |

**VIBE** scales every active module at once (50% = as set). **Mix** blends with the dry signal, which is kept in time with the effect.

Presets: Init, Dusty Soul, Cassette Dream, Lo-fi Keys, Broken Radio, Cloud Choir, Shimmer Haze, Frozen Glass, Underwater, Vintage Pad, Night Drive, Grit and Glow.

## Getting the plugin

Every push to `main` builds Windows and Mac versions on GitHub Actions. Download them from the **Releases** page (the "latest" build), and see [INSTALL.md](INSTALL.md).

## Building it yourself

Needs CMake 3.22+ and a C++17 compiler (Visual Studio on Windows, Xcode on Mac).

```
cmake -S . -B build
cmake --build build --config Release
```

JUCE 9.0.7 is downloaded automatically. Plugins end up in `build/Lumora_artefacts/Release/`.

To test presets without a DAW, build the offline renderer with `-DLUMORA_RENDER_TOOL=ON`, then run `LumoraRender input.wav outdir`. It renders a 16-bit WAV through every preset.

## Code map

- `Source/DSP.h`: the sound modules
- `Source/PluginProcessor.cpp`: signal chain, parameters, presets, state
- `Source/PluginEditor.cpp`: the interface
- `Source/Presets.h`: factory presets
- `Source/Params.h`: parameter list

## License note

Lumora is built with [JUCE](https://juce.com), which is dual-licensed under AGPLv3 and a commercial JUCE licence. Read the JUCE licence terms before you sell or distribute Lumora.
