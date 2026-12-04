// Veit SynthZ - JUCE VST3 / Standalone wrapper around VoiceCore.h
#include <juce_audio_processors/juce_audio_processors.h>
#include "VoiceCore.h"
#include "Editor.h"

class SynthZProcessor : public juce::AudioProcessor {
public:
    SynthZProcessor()
        : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          apvts(*this, nullptr, "STATE", layout()) {}

    const juce::String getName() const override { return "Veit SynthZ"; }
    void prepareToPlay(double sr, int) override { for (auto& v : voices) v.prepare((float)sr); sampleRate = sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
    }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        buf.clear();
        veit::Modulators m;
        m.formantShift = *apvts.getRawParameterValue("formant");
        m.breathMul    = *apvts.getRawParameterValue("breath");
        m.vibMul       = *apvts.getRawParameterValue("vibrato");
        m.morphBias    = *apvts.getRawParameterValue("morph");
        const float gain = juce::Decibels::decibelsToGain((float)*apvts.getRawParameterValue("gain"));
        const int instr = (int)*apvts.getRawParameterValue("instrument");
        auto* L = buf.getWritePointer(0);
        auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;

        int pos = 0;
        auto render = [&](int end) {
            for (; pos < end; ++pos) {
                float s = 0;
                for (auto& v : voices) if (v.active()) s += v.process(m);
                s *= gain; L[pos] = s; if (R) R[pos] = s;
            }
        };
        for (auto meta : midi) {
            render(meta.samplePosition);
            auto msg = meta.getMessage();
            if (msg.isNoteOn())       startNote(msg.getNoteNumber(), msg.getFloatVelocity(), instr);
            else if (msg.isNoteOff()) stopNote(msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.noteOff();
        }
        render(buf.getNumSamples());
    }

    juce::AudioProcessorEditor* createEditor() override { return new SynthZEditor(*this, apvts); }
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override {
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, d);
    }
    void setStateInformation(const void* d, int n) override {
        if (auto xml = getXmlFromBinary(d, n)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        using namespace juce;
        StringArray names;
        for (int i = 0; i < veit::kNumInstruments; ++i) names.add(veit::instrument(i).name);
        AudioProcessorValueTreeState::ParameterLayout l;
        l.add(std::make_unique<AudioParameterChoice>(ParameterID{"instrument", 1}, "Instrument", names, 0));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"morph", 1},   "Vowel Morph",  NormalisableRange<float>(-1.f, 1.f), 0.f));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"formant", 1}, "Throat Size (st)", NormalisableRange<float>(-12.f, 12.f), 0.f));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"breath", 1},  "Breath",  NormalisableRange<float>(0.f, 4.f), 1.f));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"vibrato", 1}, "Vibrato", NormalisableRange<float>(0.f, 3.f), 1.f));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"gain", 1},    "Gain (dB)", NormalisableRange<float>(-24.f, 12.f), 0.f));
        return l;
    }
    void startNote(int note, float vel, int instr) {
        veit::Voice* pick = nullptr;
        for (auto& v : voices) if (!v.active()) { pick = &v; break; }
        if (!pick) pick = &voices[nextSteal++ % voices.size()];
        pick->noteOn(note, vel, instr);
        owner[pick - voices.data()] = note;
    }
    void stopNote(int note) {
        for (size_t i = 0; i < voices.size(); ++i) if (owner[i] == note) { voices[i].noteOff(); owner[i] = -1; }
    }
    juce::AudioProcessorValueTreeState apvts;
    std::array<veit::Voice, 8> voices;
    std::array<int, 8> owner { -1,-1,-1,-1,-1,-1,-1,-1 };
    size_t nextSteal = 0; double sampleRate = 44100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SynthZProcessor)
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthZProcessor(); }
