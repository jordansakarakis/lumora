#pragma once
#include "Params.h"
#include <utility>
#include <vector>

// Factory presets. Values are in real units (Hz, ms, seconds, 0..1, 0/1 for switches,
// index for choices). Anything not listed goes back to its default, with every
// module switched off unless the preset turns it on (Tone stays on).
//
// Choice indexes: Atmos 0 Wind, 1 Rumble, 2 Vinyl. Drive 0 Tape, 1 Tube, 2 Fuzz, 3 Doom.
// Harmony 0 Octave down, 1 Minor, 2 Tritone, 3 Octave up.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p {
        { "Init", {} },
        { "Twilight", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.3f }, { ID::noiseType, 0 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.35f }, { ID::wobRate, 0.2f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.2f }, { ID::drvTone, 0.4f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.35f }, { ID::grnSize, 250.0f }, { ID::grnDens, 14.0f },
            { ID::grnSpray, 0.5f }, { ID::grnHaunt, 0.35f }, { ID::grnHarm, 0 }, { ID::grnWidth, 0.9f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.45f }, { ID::spcDecay, 9.0f }, { ID::spcDark, 0.65f },
            { ID::toneHigh, 9000.0f } } },
        { "Haunted Choir", {
            { ID::vibe, 0.55f }, { ID::wobOn, 1 }, { ID::wobAmt, 0.2f }, { ID::wobRate, 0.15f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.6f }, { ID::grnSize, 300.0f }, { ID::grnDens, 20.0f },
            { ID::grnSpray, 0.6f }, { ID::grnHaunt, 0.6f }, { ID::grnHarm, 1 }, { ID::grnRev, 0.15f }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.6f }, { ID::spcDecay, 14.0f }, { ID::spcDark, 0.55f } } },
        { "Abyss", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.4f }, { ID::noiseType, 1 },
            { ID::shdOn, 1 }, { ID::shdSub, 0.5f }, { ID::shdRing, 0.0f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.3f }, { ID::grnPitch, -12.0f }, { ID::grnHaunt, 0.3f }, { ID::grnSize, 350.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.75f }, { ID::spcDecay, 28.0f }, { ID::spcDark, 0.8f },
            { ID::toneHigh, 5000.0f } } },
        { "Blood Moon", {
            { ID::out, -5.0f }, { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.25f }, { ID::noiseType, 0 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.2f }, { ID::wobRate, 0.3f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.45f }, { ID::drvMode, 3 }, { ID::drvTone, 0.35f },
            { ID::shdOn, 1 }, { ID::shdSub, 0.3f }, { ID::shdRing, 0.35f }, { ID::shdFreq, 46.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.4f }, { ID::spcDecay, 7.0f }, { ID::spcDark, 0.6f } } },
        { "Cathedral of Ash", {
            { ID::vibe, 0.5f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.2f }, { ID::noiseType, 2 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.15f }, { ID::wobRate, 0.2f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.4f }, { ID::grnSize, 400.0f }, { ID::grnDens, 10.0f },
            { ID::grnSpray, 0.6f }, { ID::grnHaunt, 0.4f }, { ID::grnHarm, 1 }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.65f }, { ID::spcDecay, 18.0f }, { ID::spcDark, 0.45f },
            { ID::toneLow, 120.0f } } },
        { "Low Tide", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.35f }, { ID::noiseType, 1 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.5f }, { ID::wobRate, 0.12f },
            { ID::shdOn, 1 }, { ID::shdSub, 0.6f }, { ID::shdRing, 0.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.5f }, { ID::spcDecay, 10.0f }, { ID::spcDark, 0.75f },
            { ID::toneHigh, 2500.0f } } },
        { "Nightfall", {
            { ID::vibe, 0.5f }, { ID::wobOn, 1 }, { ID::wobAmt, 0.3f }, { ID::wobRate, 0.3f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.25f }, { ID::drvMode, 1 }, { ID::drvTone, 0.45f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.25f }, { ID::grnSize, 180.0f }, { ID::grnHaunt, 0.5f }, { ID::grnHarm, 0 },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.45f }, { ID::spcDecay, 6.0f }, { ID::spcDark, 0.6f },
            { ID::toneHigh, 7000.0f } } },
        { "Dread Drone", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.35f }, { ID::noiseType, 0 },
            { ID::shdOn, 1 }, { ID::shdSub, 0.4f }, { ID::shdRing, 0.2f }, { ID::shdFreq, 73.0f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.8f }, { ID::grnSize, 500.0f }, { ID::grnDens, 30.0f },
            { ID::grnSpray, 0.8f }, { ID::grnHaunt, 0.5f }, { ID::grnHarm, 2 }, { ID::grnRev, 0.3f }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.6f }, { ID::spcDecay, 20.0f }, { ID::spcDark, 0.7f } } },
        { "Witching Hour", {
            { ID::out, 4.0f }, { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.3f }, { ID::noiseType, 2 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.45f }, { ID::wobRate, 2.2f },
            { ID::shdOn, 1 }, { ID::shdSub, 0.0f }, { ID::shdRing, 0.5f }, { ID::shdFreq, 140.0f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.35f }, { ID::grnSize, 120.0f }, { ID::grnDens, 24.0f },
            { ID::grnHaunt, 0.45f }, { ID::grnHarm, 2 }, { ID::grnRev, 0.4f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.45f }, { ID::spcDecay, 8.0f }, { ID::spcDark, 0.5f } } },
        { "Eclipse", {
            { ID::out, -5.0f }, { ID::vibe, 0.5f }, { ID::drvOn, 1 }, { ID::drvAmt, 0.35f }, { ID::drvMode, 2 }, { ID::drvTone, 0.3f },
            { ID::shdOn, 1 }, { ID::shdSub, 0.45f }, { ID::shdRing, 0.0f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.2f }, { ID::grnPitch, -12.0f }, { ID::grnHaunt, 0.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.5f }, { ID::spcDecay, 12.0f }, { ID::spcDark, 0.7f },
            { ID::toneLow, 60.0f }, { ID::toneHigh, 6000.0f } } },
        { "Fog Bells", {
            { ID::vibe, 0.5f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.2f }, { ID::noiseType, 0 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.25f }, { ID::wobRate, 0.25f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.5f }, { ID::grnSize, 90.0f }, { ID::grnDens, 35.0f },
            { ID::grnSpray, 0.3f }, { ID::grnHaunt, 0.3f }, { ID::grnHarm, 3 }, { ID::grnRev, 0.2f }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.55f }, { ID::spcDecay, 15.0f }, { ID::spcDark, 0.5f } } },
    };
    return p;
}
