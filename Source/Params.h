#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Every parameter id in one place, so the processor, editor and presets agree.
namespace ID
{
    inline constexpr const char* vibe = "vibe";
    inline constexpr const char* mix  = "mix";
    inline constexpr const char* out  = "out";

    inline constexpr const char* noiseOn   = "noise_on";
    inline constexpr const char* noiseAmt  = "noise_amt";
    inline constexpr const char* noiseType = "noise_type";

    inline constexpr const char* wobOn   = "wob_on";
    inline constexpr const char* wobAmt  = "wob_amt";
    inline constexpr const char* wobRate = "wob_rate";

    inline constexpr const char* drvOn   = "drv_on";
    inline constexpr const char* drvAmt  = "drv_amt";
    inline constexpr const char* drvTone = "drv_tone";
    inline constexpr const char* drvMode = "drv_mode";

    inline constexpr const char* shdOn   = "shd_on";
    inline constexpr const char* shdSub  = "shd_sub";
    inline constexpr const char* shdRing = "shd_ring";
    inline constexpr const char* shdFreq = "shd_freq";

    inline constexpr const char* grnOn     = "grn_on";
    inline constexpr const char* grnMix    = "grn_mix";
    inline constexpr const char* grnSize   = "grn_size";
    inline constexpr const char* grnDens   = "grn_dens";
    inline constexpr const char* grnPitch  = "grn_pitch";
    inline constexpr const char* grnSpray  = "grn_spray";
    inline constexpr const char* grnHaunt  = "grn_haunt";
    inline constexpr const char* grnHarm   = "grn_harm";
    inline constexpr const char* grnRev    = "grn_rev";
    inline constexpr const char* grnWidth  = "grn_width";
    inline constexpr const char* grnFreeze = "grn_freeze";

    inline constexpr const char* spcOn   = "spc_on";
    inline constexpr const char* spcAmt  = "spc_amt";
    inline constexpr const char* spcDecay = "spc_decay";
    inline constexpr const char* spcDark  = "spc_dark";

    inline constexpr const char* toneOn   = "tone_on";
    inline constexpr const char* toneLow  = "tone_low";
    inline constexpr const char* toneHigh = "tone_high";
}

namespace ParamText
{
    inline juce::String pct (float v, int)   { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }
    inline juce::String hz (float v, int)    { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }
    inline juce::String rateHz (float v, int){ return juce::String (v, 2) + " Hz"; }
    inline juce::String ms (float v, int)    { return juce::String (juce::roundToInt (v)) + " ms"; }
    inline juce::String db (float v, int)    { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }
    inline juce::String semis (float v, int) { int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " st"; }
    inline juce::String sec (float v, int)   { return v < 10.0f ? juce::String (v, 1) + " s" : juce::String (juce::roundToInt (v)) + " s"; }
    inline juce::String perSec (float v, int){ return juce::String (juce::roundToInt (v)) + " /s"; }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto pct = [&] (const char* id, const char* name, float def)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction (ParamText::pct)));
    };
    auto flt = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, String (*fmt) (float, int))
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    auto onOff = [&] (const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    pct (ID::vibe, "Vibe", 0.5f);
    pct (ID::mix, "Mix", 1.0f);
    flt (ID::out, "Output", { -24.0f, 12.0f, 0.1f }, 0.0f, ParamText::db);

    onOff (ID::noiseOn, "Atmos On", true);
    pct (ID::noiseAmt, "Atmos Amount", 0.3f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::noiseType, 1 }, "Atmos Type", StringArray { "Wind", "Rumble", "Vinyl" }, 0));

    onOff (ID::wobOn, "Drift On", true);
    pct (ID::wobAmt, "Drift Amount", 0.35f);
    flt (ID::wobRate, "Drift Rate", skewed (0.05f, 6.0f, 0.6f), 0.25f, ParamText::rateHz);

    onOff (ID::drvOn, "Drive On", true);
    pct (ID::drvAmt, "Drive Amount", 0.3f);
    pct (ID::drvTone, "Drive Tone", 0.55f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::drvMode, 1 }, "Drive Mode", StringArray { "Tape", "Tube", "Fuzz", "Doom" }, 0));

    onOff (ID::shdOn, "Shadow On", false);
    pct (ID::shdSub, "Shadow Sub", 0.5f);
    pct (ID::shdRing, "Shadow Ring", 0.2f);
    flt (ID::shdFreq, "Shadow Ring Freq", skewed (20.0f, 400.0f, 90.0f), 55.0f, ParamText::hz);

    onOff (ID::grnOn, "Grains On", false);
    pct (ID::grnMix, "Grains Mix", 0.4f);
    flt (ID::grnSize, "Grain Size", skewed (20.0f, 500.0f, 120.0f), 140.0f, ParamText::ms);
    flt (ID::grnDens, "Grain Density", skewed (1.0f, 60.0f, 12.0f), 16.0f, ParamText::perSec);
    flt (ID::grnPitch, "Grain Pitch", { -12.0f, 12.0f, 1.0f }, 0.0f, ParamText::semis);
    pct (ID::grnSpray, "Grain Spray", 0.3f);
    pct (ID::grnHaunt, "Grain Haunt", 0.35f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::grnHarm, 1 }, "Grain Harmony", StringArray { "Octave down", "Minor", "Tritone", "Octave up" }, 0));
    pct (ID::grnRev, "Grain Reverse", 0.1f);
    pct (ID::grnWidth, "Grain Width", 0.7f);
    onOff (ID::grnFreeze, "Grain Freeze", false);

    onOff (ID::spcOn, "Abyss On", true);
    pct (ID::spcAmt, "Abyss Amount", 0.4f);
    flt (ID::spcDecay, "Abyss Decay", skewed (1.0f, 30.0f, 6.0f), 8.0f, ParamText::sec);
    pct (ID::spcDark, "Abyss Darkness", 0.6f);

    onOff (ID::toneOn, "Tone On", true);
    flt (ID::toneLow, "Low Cut", skewed (20.0f, 1000.0f, 150.0f), 20.0f, ParamText::hz);
    flt (ID::toneHigh, "High Cut", skewed (1000.0f, 20000.0f, 6000.0f), 20000.0f, ParamText::hz);

    return l;
}
