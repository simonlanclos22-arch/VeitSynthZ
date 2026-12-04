// Veit SynthZ - custom UI: instrument pads, live vowel/formant display, 5 knobs.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "VoiceCore.h"

class SynthZEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    SynthZEditor(juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s)
        : AudioProcessorEditor(p), apvts(s) {
        setSize(760, 470);
        for (int i = 0; i < veit::kNumInstruments; ++i) {
            auto& b = pads[i];
            b.setButtonText(veit::instrument(i).name);
            b.setClickingTogglesState(false);
            b.onClick = [this, i] {
                if (auto* prm = apvts.getParameter("instrument"))
                    prm->setValueNotifyingHost(prm->convertTo0to1((float)i));
            };
            addAndMakeVisible(b);
        }
        const char* ids[]   = { "morph", "formant", "breath", "vibrato", "gain" };
        const char* labels[] = { "Vowel Morph", "Throat", "Breath", "Vibrato", "Gain" };
        for (int k = 0; k < 5; ++k) {
            auto& sl = knobs[k];
            sl.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            sl.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 18);
            sl.setColour(juce::Slider::rotarySliderFillColourId, accent);
            sl.setColour(juce::Slider::thumbColourId, juce::Colours::white);
            sl.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(.8f));
            sl.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(sl);
            attach[k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ids[k], sl);
            lbl[k].setText(labels[k], juce::dontSendNotification);
            lbl[k].setJustificationType(juce::Justification::centred);
            lbl[k].setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(.6f));
            addAndMakeVisible(lbl[k]);
        }
        startTimerHz(30);
    }
    ~SynthZEditor() override { stopTimer(); }

    void paint(juce::Graphics& g) override {
        g.fillAll(bg);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(30.f, juce::Font::bold));
        g.drawText("Veit SynthZ", 24, 14, 400, 38, juce::Justification::left);
        g.setFont(juce::FontOptions(13.f));
        g.setColour(juce::Colours::white.withAlpha(.5f));
        g.drawText("human-voice synthesizer", 26, 50, 400, 18, juce::Justification::left);

        // formant display for current instrument (start vowel -> end vowel, at morph position)
        auto r = displayArea.toFloat();
        g.setColour(panel); g.fillRoundedRectangle(r, 10.f);
        const auto& I = veit::instrument(instr);
        float mt = juce::jlimit(0.f, 1.f, 0.5f + 0.5f * morph);
        if (I.vowelA == I.vowelB) mt = 0;
        const auto &a = veit::vowel(I.vowelA), &b = veit::vowel(I.vowelB);
        float ratio = std::pow(2.f, (I.formantShift + formant) / 12.f);
        juce::Path path; const int W = (int)r.getWidth();
        for (int x = 0; x <= W; ++x) {
            float f = 40.f * std::pow(5500.f / 40.f, (float)x / W), y = 0;
            for (int k = 0; k < veit::kNumFormants; ++k) {
                float fc = (a.f[k] + (b.f[k] - a.f[k]) * mt) * ratio;
                float bw = a.bw[k] + (b.bw[k] - a.bw[k]) * mt;
                float am = a.amp[k] + (b.amp[k] - a.amp[k]) * mt;
                float d = (f - fc) / (bw * 1.2f); y += am / (1.f + d * d);
            }
            float py = r.getBottom() - 10.f - juce::jlimit(0.f, 1.f, y / 1.3f) * (r.getHeight() - 24.f);
            if (x == 0) path.startNewSubPath(r.getX(), py); else path.lineTo(r.getX() + x, py);
        }
        juce::Path fill(path); fill.lineTo(r.getRight(), r.getBottom()); fill.lineTo(r.getX(), r.getBottom()); fill.closeSubPath();
        g.setColour(accent.withAlpha(.18f)); g.fillPath(fill);
        g.setColour(accent); g.strokePath(path, juce::PathStrokeType(2.f));
        g.setColour(juce::Colours::white.withAlpha(.45f)); g.setFont(juce::FontOptions(12.f));
        g.drawText(juce::String(I.name) + "  -  formant curve (40 Hz - 5.5 kHz)", r.reduced(10, 6), juce::Justification::topLeft);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(24);
        area.removeFromTop(56);
        displayArea = area.removeFromTop(130);
        area.removeFromTop(14);
        auto padRow = area.removeFromTop(96);
        int pw = padRow.getWidth() / 4;
        for (int i = 0; i < veit::kNumInstruments; ++i)
            pads[i].setBounds(juce::Rectangle<int>((i % 4) * pw, padRow.getY() + (i / 4) * 48, pw, 48).reduced(4));
        area.removeFromTop(12);
        int kw = area.getWidth() / 5;
        for (int k = 0; k < 5; ++k) {
            auto c = area.removeFromLeft(kw);
            lbl[k].setBounds(c.removeFromTop(18));
            knobs[k].setBounds(c.reduced(6));
        }
    }

private:
    void timerCallback() override {
        int i = (int)*apvts.getRawParameterValue("instrument");
        float m = *apvts.getRawParameterValue("morph"), f = *apvts.getRawParameterValue("formant");
        if (i != instr || m != morph || f != formant) { instr = i; morph = m; formant = f; repaint(displayArea); }
        for (int k = 0; k < veit::kNumInstruments; ++k) {
            bool on = (k == instr);
            pads[k].setColour(juce::TextButton::buttonColourId, on ? accent : panel);
            pads[k].setColour(juce::TextButton::textColourOffId, on ? juce::Colours::black : juce::Colours::white);
        }
    }
    juce::AudioProcessorValueTreeState& apvts;
    const juce::Colour bg{0xff14121c}, panel{0xff23202f}, accent{0xffb48cff};
    juce::TextButton pads[veit::kNumInstruments];
    juce::Slider knobs[5]; juce::Label lbl[5];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach[5];
    juce::Rectangle<int> displayArea;
    int instr = -1; float morph = 0, formant = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SynthZEditor)
};
