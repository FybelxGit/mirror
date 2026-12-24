// Mirror: holds the reference, plays both sides equally loud, and measures on a thread of its own. What a host bounces is always the untouched mix.
#pragma once
#include "Chain.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <deque>
namespace mi
{
constexpr int kLive = 32;
struct Settings { float listen = 0; bool match = true; int window = 0; bool chain = false; float amount = 1; std::array<float, kTools> tool { { 1, 1, 1, 1, 1 } }; };
struct Clock { double seconds = 0; bool playing = false, known = false; };
struct Live { std::atomic<float> mix[kLive] {}, ref[kLive] {}, listen { 0 }, mixLevel { 0 }, refLevel { 0 }, glue { 0 }, limit { 0 }, top { 0 }; std::atomic<bool> running { false }; std::atomic<double> refAt { 0 }; };

class Engine : private juce::Thread
{
public:
    Engine(); ~Engine() override; void prepare (double rate, int block); void process (float* l, float* r, int n, const Settings&, const Clock&, bool bounce, bool bypass = false);
    void open (const juce::File&, bool keepLoop = false); void drop(); juce::File file() const { const juce::ScopedLock sl (lock); return source; } void setLoop (double a, double b); void again();       // measure anew
    void build(); bool building() const { return wantBuild.load() || isBuilding.load(); } ChainSet made() const { const juce::SpinLock::ScopedLockType sl (setLock); return set; } void give (const ChainSet&); int latency() const { return chain.latency(); } std::atomic<int> builds { 0 };
    Report report() const { const juce::ScopedLock sl (lock); return rep; } Live live;
    static juce::File shelf(); static juce::File keep (const juce::File&);        // the reference is copied to a place of its own, so that a project finds it again
    void work(); bool busy() const { return want.load() || rep_loading.load(); } std::atomic<bool> threaded { true }; double loopA() const { return la; } double loopB() const { return lb; }
private:
    struct Ref { juce::AudioBuffer<float> b; double rate = 0; std::vector<Frame> frames; double spf = .04; std::array<float, 360> wave {}; double seconds() const { return b.getNumSamples() / rate; } };
    void run() override; void load(); void sumRef(); void judge(); void fit(); Summary loudTen (const std::vector<Frame>&, double spf, float& loud) const; void spectrum (std::vector<float>& ring, std::atomic<float>* to, std::atomic<float>& level);
    double sr = 48000; std::shared_ptr<Ref> ref, held; juce::SpinLock refLock; std::atomic<double> la { 0 }, lb { 0 }; mutable juce::CriticalSection lock; Report rep; juce::File source, wanted; std::atomic<bool> want { false }, wantKeep { false }, wantAgain { false }, loopNew { false }, rep_loading { false }, rateNew { false };
    juce::AbstractFifo fifo { 1 << 17 }; std::vector<float> f[6]; Chain chain; ChainSet set, held2; mutable juce::SpinLock setLock; std::atomic<bool> wantBuild { false }, isBuilding { false }; std::atomic<int> turned { 0 }; int seenTurn = 0; bool hold = false; ChainSet before; bool wasOn = false; std::vector<float> raw[2]; size_t rawAt = 0, rawHave = 0; std::vector<float> ringM, ringR; int liveAt = 0; Ruler ruler; std::deque<Frame> frames; std::vector<Frame> all; Summary refSum; float loudest = -100, refLoud = -100; bool settled = false; std::atomic<int> window { 0 }; int waveId = 0;
    float gM = 1, gR = 1, mixT = 0; std::atomic<float> tM { 1 }, tR { 1 }; double freeAt = 0; bool wasPlaying = false; juce::dsp::FFT small { 11 }; std::vector<float> sw, tmp; juce::AudioFormatManager fm; int judged = 0;
};
}
