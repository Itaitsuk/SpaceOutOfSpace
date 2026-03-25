#include "PluginEditor.h"

//==============================================================================
SpaceOutOfSpaceAudioProcessorEditor::SpaceOutOfSpaceAudioProcessorEditor
    (SpaceOutOfSpaceAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (780, 440);
    setResizable (false, false);

    auto& apvts = processor.apvts;

    // ── Pre-EQ LP ────────────────────────────────────────────────────────────
    makeKnob (lpFreqKnob,   "LP Freq");     makeLabel (lpFreqLbl,   "LP Freq");
    makeKnob (lpModRateKnob,"Mod Rate");    makeLabel (lpModRateLbl,"Mod Rate");
    makeKnob (lpModDepthKnob,"Mod Depth"); makeLabel (lpModDepthLbl,"Mod Depth");

    lpFreqAtt    = std::make_unique<SliderAttachment>(apvts,"lp_freq",    lpFreqKnob);
    lpModRateAtt = std::make_unique<SliderAttachment>(apvts,"lp_mod_rate",lpModRateKnob);
    lpModDepthAtt= std::make_unique<SliderAttachment>(apvts,"lp_mod_depth",lpModDepthKnob);

    // ── Delay ────────────────────────────────────────────────────────────────
    makeKnob (delayBpmKnob,"BPM");    makeLabel (delayBpmLbl,"BPM");
    makeKnob (delayFbKnob, "Feedback"); makeLabel (delayFbLbl,"Feedback");
    makeKnob (delayMixKnob,"Mix");    makeLabel (delayMixLbl,"Mix");

    delayBpmAtt = std::make_unique<SliderAttachment>(apvts,"delay_bpm",     delayBpmKnob);
    delayFbAtt  = std::make_unique<SliderAttachment>(apvts,"delay_feedback", delayFbKnob);
    delayMixAtt = std::make_unique<SliderAttachment>(apvts,"delay_mix",      delayMixKnob);

    delayGridBox.addItemList ({"1/32","1/16","1/8","D1/8","1/4","D1/4","1/2","D1/2","1 bar"}, 1);
    delayGridBox.setLookAndFeel (nullptr);
    addAndMakeVisible (delayGridBox);
    makeLabel (delayGridLbl, "Grid");

    delayGridAtt = std::make_unique<ComboAttachment>(apvts,"delay_grid", delayGridBox);

    // ── Reverb ───────────────────────────────────────────────────────────────
    makeKnob (revSizeKnob,"Size");   makeLabel (revSizeLbl,"Size");
    makeKnob (revDampKnob,"Damp");   makeLabel (revDampLbl,"Damp");
    makeKnob (revWidthKnob,"Width"); makeLabel (revWidthLbl,"Width");
    makeKnob (revMixKnob,"Mix");     makeLabel (revMixLbl,"Mix");

    revSizeAtt  = std::make_unique<SliderAttachment>(apvts,"rev_size", revSizeKnob);
    revDampAtt  = std::make_unique<SliderAttachment>(apvts,"rev_damp", revDampKnob);
    revWidthAtt = std::make_unique<SliderAttachment>(apvts,"rev_width",revWidthKnob);
    revMixAtt   = std::make_unique<SliderAttachment>(apvts,"rev_mix",  revMixKnob);

    // ── Post-EQ HP ───────────────────────────────────────────────────────────
    makeKnob (hpFreqKnob,"HP Freq"); makeLabel (hpFreqLbl,"HP Freq");
    hpFreqAtt = std::make_unique<SliderAttachment>(apvts,"hp_freq",hpFreqKnob);

    // ── Sample delay ─────────────────────────────────────────────────────────
    makeKnob (sdMsKnob,"L/R Delay"); makeLabel (sdMsLbl,"L/R ms");
    sdMsAtt = std::make_unique<SliderAttachment>(apvts,"sd_ms",sdMsKnob);

    // ── Output ───────────────────────────────────────────────────────────────
    makeKnob (outGainKnob,"Out Gain"); makeLabel (outGainLbl,"Out dB");
    outGainAtt = std::make_unique<SliderAttachment>(apvts,"output_gain",outGainKnob);
}

SpaceOutOfSpaceAudioProcessorEditor::~SpaceOutOfSpaceAudioProcessorEditor() {}

//==============================================================================
void SpaceOutOfSpaceAudioProcessorEditor::makeKnob (juce::Slider& s,
                                                     const juce::String&)
{
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (kAccent));
    s.setColour (juce::Slider::thumbColourId,            juce::Colour (kAccent));
    s.setColour (juce::Slider::textBoxTextColourId,      juce::Colour (kText));
    s.setColour (juce::Slider::textBoxOutlineColourId,   juce::Colours::transparentBlack);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2d333b));
    addAndMakeVisible (s);
}

void SpaceOutOfSpaceAudioProcessorEditor::makeLabel (juce::Label& l,
                                                      const juce::String& text)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
    l.setColour (juce::Label::textColourId, juce::Colour (kText));
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

//==============================================================================
void SpaceOutOfSpaceAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (kBg));

    // Section backgrounds
    auto drawSection = [&](juce::Rectangle<int> r, juce::Colour accent,
                           const juce::String& title)
    {
        g.setColour (juce::Colour (kSection));
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (accent.withAlpha (0.6f));
        g.drawRoundedRectangle (r.toFloat(), 8.0f, 1.5f);
        g.setColour (accent);
        g.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
        g.drawText (title, r.removeFromTop (18), juce::Justification::centred);
    };

    auto ac  = juce::Colour (kAccent);
    auto ac2 = juce::Colour (kAccent2);

    drawSection ({8,   8, 190, 200}, ac,  "PRE EQ  ·  LOWPASS");
    drawSection ({206, 8, 270, 200}, ac,  "PING-PONG DELAY");
    drawSection ({484, 8, 288, 200}, ac2, "REVERB");
    drawSection ({8,  216, 150, 200}, ac, "POST EQ  ·  HIGHPASS");
    drawSection ({166,216, 180, 200}, ac2,"L/R DELAY");
    drawSection ({354,216, 100, 200}, ac, "OUTPUT");

    // Title
    g.setColour (juce::Colour (kAccent));
    g.setFont (juce::Font (juce::FontOptions (22.0f).withStyle ("Bold")));
    g.drawText ("Space out of Space", juce::Rectangle<int>{484, 216, 288, 50},
                juce::Justification::centred);
    g.setColour (juce::Colour (kText).withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("by ITS", juce::Rectangle<int>{484, 250, 288, 20}, juce::Justification::centred);
}

//==============================================================================
void SpaceOutOfSpaceAudioProcessorEditor::resized()
{
    const int kSz  = 70;  // knob size
    const int kLh  = 14;  // label height
    const int kGap = 6;
    const int kRow = 8 + 20; // top of section + title bar

    // Helper: lay out a knob+label at x,y
    auto place = [&](juce::Slider& s, juce::Label& l, int x, int y)
    {
        s.setBounds (x, y, kSz, kSz);
        l.setBounds (x, y + kSz, kSz, kLh);
    };

    // ── Pre-EQ LP (section x=8, w=190) ───────────────────────────────────────
    int sx = 14;
    place (lpFreqKnob,    lpFreqLbl,    sx,       kRow);
    place (lpModRateKnob, lpModRateLbl, sx + 76,  kRow);
    // depth on second row
    place (lpModDepthKnob,lpModDepthLbl,sx + 38,  kRow + kSz + kLh + kGap);

    // ── Delay (section x=206, w=270) ─────────────────────────────────────────
    sx = 212;
    place (delayBpmKnob, delayBpmLbl, sx,      kRow);
    place (delayFbKnob,  delayFbLbl,  sx + 76, kRow);
    place (delayMixKnob, delayMixLbl, sx + 152,kRow);

    // Grid combobox
    delayGridBox.setBounds (sx, kRow + kSz + kLh + kGap + 4, 150, 24);
    delayGridLbl.setBounds (sx, kRow + kSz + kLh + kGap - kLh, 150, kLh);

    // ── Reverb (section x=484, w=288) ────────────────────────────────────────
    sx = 490;
    place (revSizeKnob, revSizeLbl, sx,       kRow);
    place (revDampKnob, revDampLbl, sx + 76,  kRow);
    place (revWidthKnob,revWidthLbl,sx + 152, kRow);
    place (revMixKnob,  revMixLbl,  sx + 228 - 76, kRow + kSz + kLh + kGap);

    // ── Post-EQ HP (section x=8, y=216) ─────────────────────────────────────
    int sy = 216 + 20 + kGap;
    place (hpFreqKnob, hpFreqLbl, 46, sy + 20);

    // ── L/R Sample delay (section x=166, y=216) ──────────────────────────────
    place (sdMsKnob, sdMsLbl, 200, sy + 20);

    // ── Output (section x=354, y=216) ────────────────────────────────────────
    place (outGainKnob, outGainLbl, 376, sy + 20);
}
