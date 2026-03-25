#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class SpaceOutOfSpaceAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpaceOutOfSpaceAudioProcessorEditor (SpaceOutOfSpaceAudioProcessor&);
    ~SpaceOutOfSpaceAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    SpaceOutOfSpaceAudioProcessor& processor;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    //-- Section helpers
    void makeKnob  (juce::Slider&, const juce::String& label);
    void makeLabel (juce::Label&, const juce::String& text);

    //-- Pre-EQ LP
    juce::Slider lpFreqKnob,  lpModRateKnob,  lpModDepthKnob;
    juce::Label  lpFreqLbl,   lpModRateLbl,   lpModDepthLbl;
    std::unique_ptr<SliderAttachment> lpFreqAtt, lpModRateAtt, lpModDepthAtt;

    //-- Delay
    juce::Slider      delayBpmKnob, delayFbKnob, delayMixKnob;
    juce::Label       delayBpmLbl,  delayFbLbl,  delayMixLbl;
    juce::ComboBox    delayGridBox;
    juce::Label       delayGridLbl;
    std::unique_ptr<SliderAttachment> delayBpmAtt, delayFbAtt, delayMixAtt;
    std::unique_ptr<ComboAttachment>  delayGridAtt;

    //-- Reverb
    juce::Slider revSizeKnob, revDampKnob, revWidthKnob, revMixKnob;
    juce::Label  revSizeLbl,  revDampLbl,  revWidthLbl,  revMixLbl;
    std::unique_ptr<SliderAttachment> revSizeAtt, revDampAtt, revWidthAtt, revMixAtt;

    //-- Post-EQ HP
    juce::Slider hpFreqKnob;
    juce::Label  hpFreqLbl;
    std::unique_ptr<SliderAttachment> hpFreqAtt;

    //-- Sample delay
    juce::Slider sdMsKnob;
    juce::Label  sdMsLbl;
    std::unique_ptr<SliderAttachment> sdMsAtt;

    //-- Output
    juce::Slider outGainKnob;
    juce::Label  outGainLbl;
    std::unique_ptr<SliderAttachment> outGainAtt;

    // Colour palette
    static constexpr auto kBg       = 0xff0d1117;
    static constexpr auto kSection  = 0xff161b22;
    static constexpr auto kAccent   = 0xff4fc3f7;
    static constexpr auto kAccent2  = 0xffb39ddb;
    static constexpr auto kText     = 0xffcdd9e5;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceOutOfSpaceAudioProcessorEditor)
};
