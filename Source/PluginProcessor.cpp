#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
const float SpaceOutOfSpaceAudioProcessor::kGridFractions[kNumGridOptions] =
{
    1.0f/32.0f, 1.0f/16.0f, 1.0f/8.0f, 3.0f/16.0f,
    1.0f/4.0f,  3.0f/8.0f,  1.0f/2.0f, 3.0f/4.0f, 1.0f
};

static const juce::StringArray kGridNames {
    "1/32","1/16","1/8","D1/8","1/4","D1/4","1/2","D1/2","1 bar"
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
SpaceOutOfSpaceAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "lp_freq", "LP Frequency",
        juce::NormalisableRange<float>(200.0f, 18000.0f, 1.0f, 0.4f), 8000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "lp_mod_rate", "LP Mod Rate",
        juce::NormalisableRange<float>(0.01f, 5.0f, 0.01f, 0.5f), 0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "lp_mod_depth", "LP Mod Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "delay_grid", "Delay Grid", kGridNames, 4));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "delay_bpm", "BPM",
        juce::NormalisableRange<float>(40.0f, 250.0f, 0.1f), 120.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "delay_feedback", "Delay Feedback",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.01f), 0.45f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "delay_mix", "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "rev_size", "Reverb Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.85f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "rev_damp", "Reverb Damp",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "rev_width", "Reverb Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "rev_mix", "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.4f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "hp_freq", "HP Frequency",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.4f), 80.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "sd_ms", "Sample Delay (ms)",
        juce::NormalisableRange<float>(0.0f, 1000.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "output_gain", "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
SpaceOutOfSpaceAudioProcessor::SpaceOutOfSpaceAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    apvts.addParameterListener ("lp_freq",      this);
    apvts.addParameterListener ("lp_mod_rate",  this);
    apvts.addParameterListener ("lp_mod_depth", this);
    apvts.addParameterListener ("hp_freq",      this);
    apvts.addParameterListener ("rev_size",     this);
    apvts.addParameterListener ("rev_damp",     this);
    apvts.addParameterListener ("rev_width",    this);
}

SpaceOutOfSpaceAudioProcessor::~SpaceOutOfSpaceAudioProcessor() {}

//==============================================================================
void SpaceOutOfSpaceAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize  = samplesPerBlock;

    juce::dsp::ProcessSpec specMono { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    lpFilterL.prepare (specMono);
    lpFilterR.prepare (specMono);
    hpFilterL.prepare (specMono);
    hpFilterR.prepare (specMono);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);

    delayBuffer.setSize (2, kMaxDelaySamples);
    delayBuffer.clear();
    delayWritePos = 0;

    sampleDelayBuf.setSize (2, kMaxSampleDelay);
    sampleDelayBuf.clear();
    sdWritePos = 0;

    // Pre-allocate reverb wet buffer — no heap alloc in processBlock
    reverbWetBuf.setSize (2, samplesPerBlock);
    reverbWetBuf.clear();

    lpModPhase = 0.0f;

    // Force all updates on first block
    lpDirty  = true;
    hpDirty  = true;
    revDirty = true;
}

void SpaceOutOfSpaceAudioProcessor::releaseResources() {}

//==============================================================================
// These are always called on the audio thread (from processBlock)
void SpaceOutOfSpaceAudioProcessor::updateLowpass (float freq)
{
    freq = juce::jlimit (100.0f, 20000.0f, freq);
    // Stack-allocate coefficients — no heap alloc
    auto c = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, freq, 0.707f);
    *lpFilterL.coefficients = *c;
    *lpFilterR.coefficients = *c;
}

void SpaceOutOfSpaceAudioProcessor::updateHighpass()
{
    float freq = apvts.getRawParameterValue ("hp_freq")->load();
    freq = juce::jlimit (20.0f, 2000.0f, freq);
    auto c = juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, freq, 0.707f);
    *hpFilterL.coefficients = *c;
    *hpFilterR.coefficients = *c;
}

void SpaceOutOfSpaceAudioProcessor::updateReverb()
{
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize   = apvts.getRawParameterValue ("rev_size")->load();
    rp.damping    = apvts.getRawParameterValue ("rev_damp")->load();
    rp.width      = apvts.getRawParameterValue ("rev_width")->load();
    rp.wetLevel   = 1.0f;
    rp.dryLevel   = 0.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
}

// Called on message thread — only sets flags
void SpaceOutOfSpaceAudioProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == "lp_freq" || id == "lp_mod_rate" || id == "lp_mod_depth")
        lpDirty = true;
    else if (id == "hp_freq")
        hpDirty = true;
    else if (id.startsWith ("rev_"))
        revDirty = true;
}

//==============================================================================
void SpaceOutOfSpaceAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                   juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int totalCh    = getTotalNumOutputChannels();

    for (int ch = totalCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // ── Apply pending parameter updates (audio thread only) ──────────────────
    if (hpDirty.exchange (false))  updateHighpass();
    if (revDirty.exchange (false)) updateReverb();
    // LP handled below with modulation

    // ── 1. Pre-EQ lowpass with LFO modulation ────────────────────────────────
    {
        float baseFreq = apvts.getRawParameterValue ("lp_freq")->load();
        float modRate  = apvts.getRawParameterValue ("lp_mod_rate")->load();
        float modDepth = apvts.getRawParameterValue ("lp_mod_depth")->load();
        lpDirty = false; // consumed here

        float phaseInc = juce::MathConstants<float>::twoPi * modRate / (float)currentSampleRate;

        float* dataL = buffer.getWritePointer (0);
        float* dataR = buffer.getWritePointer (1);

        // Update coefficients once per sub-block of 32 samples — smooth enough,
        // no per-sample heap allocation
        constexpr int kSubBlock = 32;
        for (int s = 0; s < numSamples; s += kSubBlock)
        {
            float mod  = std::sin (lpModPhase) * modDepth;
            float freq = baseFreq * std::pow (2.0f, mod * 2.0f);
            updateLowpass (freq);

            int end = juce::jmin (s + kSubBlock, numSamples);
            for (int i = s; i < end; ++i)
            {
                lpModPhase += phaseInc;
                if (lpModPhase > juce::MathConstants<float>::twoPi)
                    lpModPhase -= juce::MathConstants<float>::twoPi;

                dataL[i] = lpFilterL.processSample (dataL[i]);
                dataR[i] = lpFilterR.processSample (dataR[i]);
            }
        }
    }

    // ── 2. Ping-pong delay ───────────────────────────────────────────────────
    {
        float bpm      = apvts.getRawParameterValue ("delay_bpm")->load();
        int   gridIdx  = juce::jlimit (0, kNumGridOptions - 1,
                            (int) apvts.getRawParameterValue ("delay_grid")->load());
        float fraction = kGridFractions[gridIdx];
        float feedback = apvts.getRawParameterValue ("delay_feedback")->load();
        float mix      = apvts.getRawParameterValue ("delay_mix")->load();

        float beatsPerSec  = bpm / 60.0f;
        int   delaySamples = juce::jlimit (1, kMaxDelaySamples / 2 - 1,
            (int)((fraction * 4.0f / beatsPerSec) * currentSampleRate));

        float* dL   = delayBuffer.getWritePointer (0);
        float* dR   = delayBuffer.getWritePointer (1);
        float* bufL = buffer.getWritePointer (0);
        float* bufR = buffer.getWritePointer (1);

        for (int s = 0; s < numSamples; ++s)
        {
            float inL = bufL[s];
            float inR = bufR[s];

            int readPos = delayWritePos - delaySamples;
            if (readPos < 0) readPos += kMaxDelaySamples;

            float delL = dL[readPos];
            float delR = dR[readPos];

            dL[delayWritePos] = inL + delR * feedback;
            dR[delayWritePos] = inR + delL * feedback;

            bufL[s] = inL + delR * mix;
            bufR[s] = inR + delL * mix;

            if (++delayWritePos >= kMaxDelaySamples) delayWritePos = 0;
        }
    }

    // ── 3. Reverb (dry+wet mix using pre-allocated buffer) ───────────────────
    {
        float revMix = apvts.getRawParameterValue ("rev_mix")->load();

        // Copy current signal into pre-allocated wet buffer
        for (int ch = 0; ch < 2; ++ch)
            reverbWetBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        juce::dsp::AudioBlock<float> wetBlock (reverbWetBuf);
        juce::dsp::ProcessContextReplacing<float> ctx (wetBlock);
        reverb.process (ctx);

        // Blend: buffer = buffer + wet*revMix  (dry is already in buffer)
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.addFromWithRamp (ch, 0, reverbWetBuf.getReadPointer (ch),
                                   numSamples, revMix, revMix);
    }

    // ── 4. Post-EQ highpass ──────────────────────────────────────────────────
    {
        float* dataL = buffer.getWritePointer (0);
        float* dataR = buffer.getWritePointer (1);
        for (int s = 0; s < numSamples; ++s)
        {
            dataL[s] = hpFilterL.processSample (dataL[s]);
            dataR[s] = hpFilterR.processSample (dataR[s]);
        }
    }

    // ── 5. L/R sample delay ──────────────────────────────────────────────────
    {
        float sdMs      = apvts.getRawParameterValue ("sd_ms")->load();
        int   sdSamples = juce::jlimit (0, kMaxSampleDelay - 1,
                              (int)(sdMs * 0.001f * currentSampleRate));

        float* sdL  = sampleDelayBuf.getWritePointer (0);
        float* sdR  = sampleDelayBuf.getWritePointer (1);
        float* bufL = buffer.getWritePointer (0);
        float* bufR = buffer.getWritePointer (1);

        for (int s = 0; s < numSamples; ++s)
        {
            sdL[sdWritePos] = bufL[s];
            sdR[sdWritePos] = bufR[s];

            if (sdSamples > 0)
            {
                int readPos = sdWritePos - sdSamples;
                if (readPos < 0) readPos += kMaxSampleDelay;
                bufR[s] = sdR[readPos];
            }

            if (++sdWritePos >= kMaxSampleDelay) sdWritePos = 0;
        }
    }

    // ── 6. Output gain ───────────────────────────────────────────────────────
    buffer.applyGain (juce::Decibels::decibelsToGain (
        apvts.getRawParameterValue ("output_gain")->load()));
}

//==============================================================================
void SpaceOutOfSpaceAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void SpaceOutOfSpaceAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SpaceOutOfSpaceAudioProcessor::createEditor()
{
    return new SpaceOutOfSpaceAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpaceOutOfSpaceAudioProcessor();
}
