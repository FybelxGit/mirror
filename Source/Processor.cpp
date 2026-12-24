#include "Processor.h"
#include "Editor.h"
namespace mi
{
static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using namespace juce; std::vector<std::unique_ptr<RangedAudioParameter>> p; p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id::listen, 1 }, "Listen", NormalisableRange<float> (0, 100), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < .5f ? String ("Mix") : v > 99.5f ? String ("Reference") : String (roundToInt (v)); })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id::match, 1 }, "Equally loud", true)); p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::window, 1 }, "Measure", StringArray { "Last 10 seconds", "Whole song" }, 0));
    auto pc = [&] (const String& i, const String& n) { p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { i, 1 }, n, NormalisableRange<float> (0, 150), 100.0f, AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)); }))); }; static const char* const names[] { "EQ", "Glue", "Warmth", "Width", "Loudness" }; p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id::chain, 1 }, "Master chain", false)); pc (id::amount, "Chain amount"); for (int i = 0; i < kTools; ++i) pc (id::tool[i], names[i]); return { p.begin(), p.end() };
}
Processor::Processor() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "MIRROR", layout()) { pListen = apvts.getRawParameterValue (id::listen); pMatch = apvts.getRawParameterValue (id::match); pWindow = apvts.getRawParameterValue (id::window); pChain = apvts.getRawParameterValue (id::chain); pAmount = apvts.getRawParameterValue (id::amount); for (int i = 0; i < kTools; ++i) pTool[i] = apvts.getRawParameterValue (id::tool[i]); }
void Processor::set (const juce::String& i, float v) { if (auto* p = apvts.getParameter (i)) { const float n = p->convertTo0to1 (v); if (std::abs (p->getValue() - n) > 1e-7f) p->setValueNotifyingHost (n); } }
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainInputChannelSet() == l.getMainOutputChannelSet() && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()); }
void Processor::prepareToPlay (double r, int n) { rate = r; engine.prepare (r, n); setLatencySamples (engine.latency()); }
void Processor::run (juce::AudioBuffer<float>& b, bool bypass)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || b.getNumChannels() == 0) return; Clock c; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition()) { c.playing = p->getIsPlaying(); if (const auto s = p->getTimeInSeconds()) { c.seconds = *s; c.known = true; } else if (const auto k = p->getTimeInSamples()) { c.seconds = (double) *k / rate; c.known = true; } }
    const Settings s { *pListen * .01f, *pMatch > .5f, (int) pWindow->load(), *pChain > .5f, *pAmount * .01f, { { *pTool[0] * .01f, *pTool[1] * .01f, *pTool[2] * .01f, *pTool[3] * .01f, *pTool[4] * .01f } } }; const bool out = isNonRealtime();
    if (b.getNumChannels() == 1) { float tmp[512]; float* m = b.getWritePointer (0); for (int i = 0; i < n; i += 512) { const int k = juce::jmin (512, n - i); std::copy (m + i, m + i + k, tmp); engine.process (m + i, tmp, k, s, c, out, bypass); for (int j = 0; j < k; ++j) m[i + j] = (m[i + j] + tmp[j]) * .5f; c.seconds += k / rate; } return; }
    engine.process (b.getWritePointer (0), b.getWritePointer (1), n, s, c, out, bypass);
}
void Processor::getStateInformation (juce::MemoryBlock& m) { auto t = apvts.copyState(); const auto f = engine.file(); t.setProperty ("reference", f == juce::File() ? juce::String() : f.getFullPathName(), nullptr); t.setProperty ("from", engine.loopA(), nullptr); t.setProperty ("to", engine.loopB(), nullptr); t.setProperty ("size", width, nullptr); t.setProperty ("master", engine.made().write(), nullptr); t.setProperty ("open", chainOpen, nullptr); juce::MemoryOutputStream o (m, false); t.writeToStream (o); }
void Processor::setStateInformation (const void* d, int n)
{
    auto t = juce::ValueTree::readFromData (d, (size_t) n); if (! t.isValid() || ! t.hasType ("MIRROR")) return; width = juce::jlimit (720, 2880, (int) t.getProperty ("size", 1200)); const juce::String path = t["reference"].toString(); const double a = t.getProperty ("from", 0.0), b = t.getProperty ("to", 0.0); engine.give (ChainSet::read (t["master"].toString())); chainOpen = (bool) t.getProperty ("open", false); for (auto p : { "reference", "from", "to", "size", "master", "open" }) t.removeProperty (p, nullptr); apvts.replaceState (t);
    if (path.isEmpty() || ! juce::File::isAbsolutePath (path)) { engine.drop(); return; } juce::File f (path); if (! f.existsAsFile()) if (const auto g = Engine::shelf().getChildFile (path.fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false)); g.existsAsFile()) f = g; engine.setLoop (a, b); engine.open (f, b > a);
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new mi::Processor(); }
