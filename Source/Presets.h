#pragma once
#include "Params.h"
#include <utility>
#include <vector>

// Factory presets. Values are in real units (Hz, ms, 0..1, 0/1 for switches,
// index for choices). Anything not listed goes back to its default, with every
// module switched off unless the preset turns it on.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p {
        { "Init", {} },
        { "Dusty Soul", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.45f }, { ID::noiseType, 0 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.3f }, { ID::wobRate, 0.6f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.35f }, { ID::drvTone, 0.4f }, { ID::drvMode, 0 },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.2f }, { ID::spcSize, 0.45f },
            { ID::toneLow, 80.0f }, { ID::toneHigh, 9000.0f } } },
        { "Cassette Dream", {
            { ID::vibe, 0.6f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.35f }, { ID::noiseType, 1 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.6f }, { ID::wobRate, 1.2f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.3f }, { ID::drvTone, 0.35f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.3f }, { ID::spcSize, 0.6f },
            { ID::toneHigh, 7000.0f } } },
        { "Lo-fi Keys", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.35f },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.25f }, { ID::wobRate, 0.5f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.3f }, { ID::drvMode, 1 }, { ID::drvTone, 0.45f },
            { ID::crsOn, 1 }, { ID::crsAmt, 0.6f }, { ID::crsBits, 9.0f }, { ID::crsRate, 11000.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.2f },
            { ID::toneLow, 120.0f }, { ID::toneHigh, 6000.0f } } },
        { "Broken Radio", {
            { ID::vibe, 0.6f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.3f }, { ID::noiseType, 1 },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.2f }, { ID::wobRate, 2.5f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.6f }, { ID::drvMode, 2 }, { ID::drvTone, 0.5f },
            { ID::crsOn, 1 }, { ID::crsAmt, 0.8f }, { ID::crsBits, 6.0f }, { ID::crsRate, 6000.0f },
            { ID::toneLow, 500.0f }, { ID::toneHigh, 4000.0f } } },
        { "Cloud Choir", {
            { ID::vibe, 0.55f }, { ID::wobOn, 1 }, { ID::wobAmt, 0.2f }, { ID::wobRate, 0.4f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.55f }, { ID::grnSize, 220.0f }, { ID::grnDens, 22.0f },
            { ID::grnSpray, 0.5f }, { ID::grnShim, 0.35f }, { ID::grnRev, 0.1f }, { ID::grnWidth, 0.9f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.55f }, { ID::spcSize, 0.85f }, { ID::spcDamp, 0.4f } } },
        { "Shimmer Haze", {
            { ID::vibe, 0.5f }, { ID::grnOn, 1 }, { ID::grnMix, 0.45f }, { ID::grnSize, 300.0f }, { ID::grnDens, 18.0f },
            { ID::grnSpray, 0.4f }, { ID::grnShim, 0.7f }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.6f }, { ID::spcSize, 0.9f }, { ID::spcDamp, 0.3f },
            { ID::toneLow, 150.0f } } },
        { "Frozen Glass", {
            { ID::vibe, 0.5f }, { ID::grnOn, 1 }, { ID::grnMix, 0.75f }, { ID::grnSize, 80.0f }, { ID::grnDens, 40.0f },
            { ID::grnPitch, 7.0f }, { ID::grnSpray, 0.2f }, { ID::grnShim, 0.25f }, { ID::grnRev, 0.3f }, { ID::grnWidth, 1.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.4f }, { ID::spcSize, 0.75f } } },
        { "Underwater", {
            { ID::vibe, 0.6f }, { ID::wobOn, 1 }, { ID::wobAmt, 0.5f }, { ID::wobRate, 0.3f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.25f }, { ID::grnSize, 300.0f }, { ID::grnPitch, -12.0f }, { ID::grnShim, 0.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.5f }, { ID::spcSize, 0.7f }, { ID::spcDamp, 0.8f },
            { ID::toneHigh, 1200.0f } } },
        { "Vintage Pad", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.25f },
            { ID::wobOn, 1 }, { ID::wobAmt, 0.4f }, { ID::wobRate, 0.4f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.2f },
            { ID::grnOn, 1 }, { ID::grnMix, 0.3f }, { ID::grnSize, 400.0f }, { ID::grnDens, 10.0f },
            { ID::grnSpray, 0.7f }, { ID::grnRev, 0.3f }, { ID::grnShim, 0.1f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.45f }, { ID::spcSize, 0.8f },
            { ID::toneHigh, 8000.0f } } },
        { "Night Drive", {
            { ID::vibe, 0.5f }, { ID::wobOn, 1 }, { ID::wobAmt, 0.15f },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.25f }, { ID::drvMode, 1 },
            { ID::grnOn, 1 }, { ID::grnMix, 0.25f }, { ID::grnSize, 150.0f }, { ID::grnPitch, 12.0f }, { ID::grnShim, 0.2f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.35f }, { ID::spcSize, 0.7f },
            { ID::toneLow, 100.0f } } },
        { "Grit and Glow", {
            { ID::vibe, 0.55f }, { ID::noiseOn, 1 }, { ID::noiseAmt, 0.2f }, { ID::noiseType, 1 },
            { ID::drvOn, 1 }, { ID::drvAmt, 0.55f }, { ID::drvTone, 0.6f },
            { ID::crsOn, 1 }, { ID::crsAmt, 0.4f }, { ID::crsBits, 12.0f }, { ID::crsRate, 16000.0f },
            { ID::spcOn, 1 }, { ID::spcAmt, 0.25f } } },
    };
    return p;
}
