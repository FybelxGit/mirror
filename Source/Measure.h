// Mirror: the measuring. The same ruler for both sides: loudness after ITU-R BS.1770, the tone in 64 narrow bands, width and punch.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
namespace mi
{
constexpr int kTones = 64, kBands = 6; constexpr float kLow = 25, kHigh = 18000;
inline const char* bandName (int i) { static const char* n[] { "Sub", "Bass", "Low mid", "Mid", "Presence", "Air" }; return n[i]; }
inline float bandEdge (int i) { static const float e[] { 25, 60, 150, 500, 2000, 6000, 18000 }; return e[i]; }
struct Frame { std::array<float, kTones> tone {}; float mid = 0, side = 0, k = 0, peak = 0; };
struct Summary { std::array<float, kTones> tone {}; std::array<float, kBands> band {}; float lufs = -100, width = 0, punch = 0; int frames = 0; bool ok() const { return frames > 20 && lufs > -60; } };

/** Cuts sound into frames of about 43 ms. */
class Ruler
{
public:
    void prepare (double rate); int hop() const { return H; } double secondsPerFrame() const { return H / sr; }
    template <class F> void feed (const float* l, const float* r, int n, F&& out) { for (int i = 0; i < n; ++i) if (put (l[i], r[i])) out (static_cast<const Frame&> (frame)); }
    static Summary sum (const Frame* f, size_t n);
private:
    bool put (float l, float r); void finish(); double sr = 48000; int N = 4096, H = 2048, at = 0, since = 0; std::vector<float> rl, rr, win, work; std::unique_ptr<juce::dsp::FFT> fft; std::array<std::vector<std::pair<int, float>>, kTones> bins;
    struct Bi { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {}; double go (double x, int c) { const double y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; } } shelf, high; double sm = 0, ss = 0, sk = 0; float pk = 0; Frame frame;
};
/** What stands between the two, at equal loudness. Positive: the mix has more. */
struct Report
{
    bool hasRef = false, hasMix = false, loading = false; juce::String refName, trouble; float alike = 0, mixLufs = -100, refLufs = -100, gain = 0, mixWidth = 0, refWidth = 0, mixPunch = 0, refPunch = 0; std::array<float, kBands> band {}; std::array<float, kTones> tone {}; double loopA = 0, loopB = 0, length = 0; std::array<float, 360> wave {}; int waveId = 0; bool building = false; float built = 0; juce::String note;
    static float likeness (const std::array<float, kBands>&, float width, float punch); juce::String headline() const, advice() const;
};
}
