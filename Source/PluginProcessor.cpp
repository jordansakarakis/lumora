#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

LumoraProcessor::LumoraProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LUMORA", createLayout())
{
    setCurrentProgram (1); // open on "Dusty Soul" so it sounds good straight away
}

bool LumoraProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void LumoraProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    noise.prepare (sr);
    wobble.prepare (sr);
    drive.prepare (sr);
    crush.prepare (sr);
    grains.prepare (sr);
    reverb.setSampleRate (sr);
    reverb.reset();

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    lowCut.prepare (spec);
    highCut.prepare (spec);
    lowCut.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    highCut.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lowCut.setResonance (0.6f);
    highCut.setResonance (0.6f);

    dryBuffer.setSize (2, juce::jmax (1, samplesPerBlock));
    latency = wobble.latencySamples();
    for (auto& d : dryDelay) d.assign ((size_t) juce::jmax (1, latency), 0.0f);
    dryDelayPos = 0;
    setLatencySamples (latency);

    for (auto* s : { &sMix, &sOut, &sNoise, &sWob, &sDrvOn, &sDrvAmt, &sCrs, &sGrn })
        s->reset (sr, 0.03);
    sMix.setCurrentAndTargetValue (p (ID::mix));
    sOut.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p (ID::out)));
}

void LumoraProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    if (getTotalNumInputChannels() == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);
    for (int c = 2; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);

    if (dryBuffer.getNumSamples() < n)
        dryBuffer.setSize (2, n, false, false, true);
    for (int c = 0; c < 2; ++c)
        dryBuffer.copyFrom (c, 0, buffer, c, 0, n);

    // ---- read controls. Vibe scales every module's intensity (50% = as set).
    const float vibeScale = p (ID::vibe) * 2.0f;
    auto intensity = [&] (float a) { return juce::jmin (1.0f, a * vibeScale); };
    auto blend     = [&] (float a) { return juce::jmin (1.0f, a * (0.5f + 0.5f * vibeScale)); };
    auto on        = [&] (const char* id) { return p (id) > 0.5f; };

    sMix.setTargetValue (p (ID::mix));
    sOut.setTargetValue (juce::Decibels::decibelsToGain (p (ID::out)));
    sNoise.setTargetValue (on (ID::noiseOn) ? intensity (p (ID::noiseAmt)) * 0.06f : 0.0f);
    sWob.setTargetValue (on (ID::wobOn) ? intensity (p (ID::wobAmt)) : 0.0f);
    sDrvOn.setTargetValue (on (ID::drvOn) ? 1.0f : 0.0f);
    sDrvAmt.setTargetValue (intensity (p (ID::drvAmt)));
    sCrs.setTargetValue (on (ID::crsOn) ? blend (p (ID::crsAmt)) : 0.0f);
    sGrn.setTargetValue (on (ID::grnOn) ? blend (p (ID::grnMix)) : 0.0f);

    const int noiseType = (int) p (ID::noiseType);
    const float wobRate = p (ID::wobRate);
    const int drvMode = (int) p (ID::drvMode);
    drive.setTone (p (ID::drvTone));
    const float bits = p (ID::crsBits);
    const float crsRate = juce::jmin (p (ID::crsRate), (float) sr);

    lumora::Grains::Settings gs;
    gs.sizeMs = p (ID::grnSize);
    gs.density = p (ID::grnDens);
    gs.pitch = p (ID::grnPitch);
    gs.spray = p (ID::grnSpray);
    gs.shimmer = p (ID::grnShim);
    gs.reverse = p (ID::grnRev);
    gs.width = p (ID::grnWidth);
    gs.freeze = on (ID::grnFreeze);

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    // ---- per-sample colour chain: noise > wobble > drive > crush > grains
    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        noise.process (l, r, sNoise.getNextValue(), noiseType);
        wobble.process (l, r, sWob.getNextValue(), wobRate);
        drive.process (l, r, sDrvOn.getNextValue(), sDrvAmt.getNextValue(), drvMode);
        crush.process (l, r, sCrs.getNextValue(), bits, crsRate);

        const float g = sGrn.getNextValue();
        if (g > 1.0e-4f)
        {
            float gl, gr;
            grains.process (l, r, gs, gl, gr);
            l += (gl - l) * g;
            r += (gr - r) * g;
        }
        else
        {
            grains.writeOnly (l, r, gs.freeze);
        }
        L[i] = l;
        R[i] = r;
    }

    // ---- space (reverb). Always runs so tails fade out naturally when switched off.
    {
        juce::Reverb::Parameters rp;
        const float amt = on (ID::spcOn) ? blend (p (ID::spcAmt)) : 0.0f;
        rp.roomSize = 0.3f + 0.68f * p (ID::spcSize);
        rp.damping = p (ID::spcDamp);
        // juce::Reverb scales dry by 2 and wet by 3 internally, so these are pre-divided.
        rp.wetLevel = amt * 0.2f;
        rp.dryLevel = (1.0f - amt * 0.35f) * 0.5f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
    }

    // ---- tone, then dry/wet mix (dry is delayed to line up with the wobble delay) and output
    const bool toneOn = on (ID::toneOn);
    lowCut.setCutoffFrequency (toneOn ? p (ID::toneLow) : 20.0f);
    highCut.setCutoffFrequency (juce::jmin (toneOn ? p (ID::toneHigh) : 20000.0f, (float) sr * 0.45f));
    const float* dL = dryBuffer.getReadPointer (0);
    const float* dR = dryBuffer.getReadPointer (1);
    float peak = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        float l = highCut.processSample (0, lowCut.processSample (0, L[i]));
        float r = highCut.processSample (1, lowCut.processSample (1, R[i]));

        float dl = dL[i], dr = dR[i];
        if (latency > 0)
        {
            const float pl = dryDelay[0][(size_t) dryDelayPos], pr = dryDelay[1][(size_t) dryDelayPos];
            dryDelay[0][(size_t) dryDelayPos] = dl;
            dryDelay[1][(size_t) dryDelayPos] = dr;
            dryDelayPos = (dryDelayPos + 1) % latency;
            dl = pl; dr = pr;
        }

        const float m = sMix.getNextValue(), gOut = sOut.getNextValue();
        l = (dl + (l - dl) * m) * gOut;
        r = (dr + (r - dr) * m) * gOut;
        if (! std::isfinite (l)) l = 0.0f;
        if (! std::isfinite (r)) r = 0.0f;
        L[i] = juce::jlimit (-4.0f, 4.0f, l);
        R[i] = juce::jlimit (-4.0f, 4.0f, r);
        peak = juce::jmax (peak, std::abs (L[i]), std::abs (R[i]));
    }
    outputLevel.store (juce::jmax (peak, outputLevel.load() * 0.85f));
}

// ------------------------------------------------------------------ presets
int LumoraProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String LumoraProcessor::getProgramName (int index)
{
    const auto& ps = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? juce::String (ps[(size_t) index].name) : juce::String();
}

void LumoraProcessor::setCurrentProgram (int index)
{
    const auto& ps = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) ps.size())) return;
    currentProgram = index;
    const auto& preset = ps[(size_t) index];

    for (auto* param : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param);
        if (rp == nullptr) continue;
        const auto id = rp->getParameterID();
        float norm = rp->getDefaultValue();
        if ((id.endsWith ("_on") && id != ID::toneOn) || id == ID::grnFreeze) norm = 0.0f;
        for (const auto& [pid, value] : preset.values)
            if (id == pid) norm = rp->convertTo0to1 (value);
        rp->setValueNotifyingHost (norm);
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

// ------------------------------------------------------------------ state
void LumoraProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LumoraProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", currentProgram);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* LumoraProcessor::createEditor() { return new LumoraEditor (*this); }

#if ! LUMORA_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LumoraProcessor(); }
#endif
