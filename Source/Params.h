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

    inline constexpr const char* crsOn   = "crs_on";
    inline constexpr const char* crsAmt  = "crs_amt";
    inline constexpr const char* crsBits = "crs_bits";
    inline constexpr const char* crsRate = "crs_rate";

    inline constexpr const char* grnOn     = "grn_on";
    inline constexpr const char* grnMix    = "grn_mix";
    inline constexpr const char* grnSize   = "grn_size";
    inline constexpr const char* grnDens   = "grn_dens";
    inline constexpr const char* grnPitch  = "grn_pitch";
    inline constexpr const char* grnSpray  = "grn_spray";
    inline constexpr const char* grnShim   = "grn_shim";
    inline constexpr const char* grnRev    = "grn_rev";
    inline constexpr const char* grnWidth  = "grn_width";
    inline constexpr const char* grnFreeze = "grn_freeze";

    inline constexpr const char* spcOn   = "spc_on";
    inline constexpr const char* spcAmt  = "spc_amt";
    inline constexpr const char* spcSize = "spc_size";
    inline constexpr const char* spcDamp = "spc_damp";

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
    inline juce::String bits (float v, int)  { return juce::String (v, 1) + " bit"; }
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

    onOff (ID::noiseOn, "Noise On", true);
    pct (ID::noiseAmt, "Noise Amount", 0.35f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::noiseType, 1 }, "Noise Type", StringArray { "Vinyl", "Tape" }, 0));

    onOff (ID::wobOn, "Wobble On", true);
    pct (ID::wobAmt, "Wobble Amount", 0.3f);
    flt (ID::wobRate, "Wobble Rate", skewed (0.1f, 6.0f, 1.0f), 0.7f, ParamText::rateHz);

    onOff (ID::drvOn, "Drive On", true);
    pct (ID::drvAmt, "Drive Amount", 0.3f);
    pct (ID::drvTone, "Drive Tone", 0.55f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::drvMode, 1 }, "Drive Mode", StringArray { "Tape", "Tube", "Fuzz" }, 0));

    onOff (ID::crsOn, "Crush On", false);
    pct (ID::crsAmt, "Crush Mix", 0.5f);
    flt (ID::crsBits, "Crush Bits", { 3.0f, 16.0f, 0.1f }, 10.0f, ParamText::bits);
    flt (ID::crsRate, "Crush Rate", skewed (1000.0f, 44100.0f, 8000.0f), 12000.0f, ParamText::hz);

    onOff (ID::grnOn, "Grains On", false);
    pct (ID::grnMix, "Grains Mix", 0.4f);
    flt (ID::grnSize, "Grain Size", skewed (20.0f, 500.0f, 120.0f), 140.0f, ParamText::ms);
    flt (ID::grnDens, "Grain Density", skewed (1.0f, 60.0f, 12.0f), 16.0f, ParamText::perSec);
    flt (ID::grnPitch, "Grain Pitch", { -12.0f, 12.0f, 1.0f }, 0.0f, ParamText::semis);
    pct (ID::grnSpray, "Grain Spray", 0.3f);
    pct (ID::grnShim, "Grain Shimmer", 0.2f);
    pct (ID::grnRev, "Grain Reverse", 0.1f);
    pct (ID::grnWidth, "Grain Width", 0.7f);
    onOff (ID::grnFreeze, "Grain Freeze", false);

    onOff (ID::spcOn, "Space On", true);
    pct (ID::spcAmt, "Space Amount", 0.25f);
    pct (ID::spcSize, "Space Size", 0.6f);
    pct (ID::spcDamp, "Space Damping", 0.5f);

    onOff (ID::toneOn, "Tone On", true);
    flt (ID::toneLow, "Low Cut", skewed (20.0f, 1000.0f, 150.0f), 20.0f, ParamText::hz);
    flt (ID::toneHigh, "High Cut", skewed (1000.0f, 20000.0f, 6000.0f), 20000.0f, ParamText::hz);

    return l;
}
