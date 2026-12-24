#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
namespace mi
{
namespace id { inline const juce::String listen { "listen" }, match { "match" }, window { "window" }, chain { "chain" }, amount { "amount" }; inline const juce::String tool[kTools] { "eq", "glue", "warmth", "width", "loudness" }; }
class Processor : public juce::AudioProcessor
{
public:
    Processor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, false); } void processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { run (b, true); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Mirror"; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Mirror"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override; float value (const juce::String& p) const { return apvts.getRawParameterValue (p)->load(); } void set (const juce::String&, float);
    juce::AudioProcessorValueTreeState apvts; Engine engine; int width = 1200; bool chainOpen = false;
private:
    void run (juce::AudioBuffer<float>&, bool bypass); std::atomic<float>*pListen, *pMatch, *pWindow, *pChain, *pAmount, *pTool[kTools]; double rate = 48000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
