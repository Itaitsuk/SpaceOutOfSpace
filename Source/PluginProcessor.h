#pragma once
#include <JuceHeader.h>
#include <atomic>

//==============================================================================
class SpaceOutOfSpaceAudioProcessor : public juce::AudioProcessor,
                                      public juce::AudioProcessorValueTreeState::Listener
{
public:
    SpaceOutOfSpaceAudioProcessor();
    ~SpaceOutOfSpaceAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Space out of Space"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Called on message thread — only sets dirty flags
    void parameterChanged (const juce::String& paramID, float newValue) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int kNumGridOptions = 9;
    static const float kGridFractions[kNumGridOptions];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //-- Pre-EQ lowpass + LFO modulation --------------------------------------
    juce::dsp::IIR::Filter<float> lpFilterL, lpFilterR;
    float lpModPhase = 0.0f;

    //-- Ping-pong delay -------------------------------------------------------
    static constexpr int kMaxDelaySamples = 192000 * 3;
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;

    //-- Reverb ----------------------------------------------------------------
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> reverbWetBuf; // pre-allocated, no alloc in audio callback

    //-- Post-EQ highpass ------------------------------------------------------
    juce::dsp::IIR::Filter<float> hpFilterL, hpFilterR;

    //-- L/R sample delay ------------------------------------------------------
    static constexpr int kMaxSampleDelay = 192000; // 1 s @ 192k
    juce::AudioBuffer<float> sampleDelayBuf;
    int sdWritePos = 0;

    double currentSampleRate = 44100.0;
    int    currentBlockSize  = 512;

    // Called on audio thread only
    void updateLowpass (float freq);
    void updateHighpass();
    void updateReverb();

    // Set on message thread, consumed+cleared on audio thread
    std::atomic<bool> lpDirty  { false };
    std::atomic<bool> hpDirty  { false };
    std::atomic<bool> revDirty { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceOutOfSpaceAudioProcessor)
};
