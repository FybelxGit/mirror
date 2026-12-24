// Mirror: the master chain. Five tools in a row, set by ear of the machine: EQ, Glue, Warmth, Width, Loudness.
// The sound always leaves by the same small delay, whether the chain is on or not, so nothing shifts when it is switched.
#pragma once
#include "Measure.h"
namespace mi
{
constexpr int kEq = 11; enum Tool { kToolEq, kToolGlue, kToolWarmth, kToolWidth, kToolLoud, kTools };
inline float eqFreq (int i) { static const float f[] { 45, 75, 130, 230, 400, 700, 1250, 2300, 4200, 7500, 11500 }; return f[i]; }
struct ChainSet
{
    std::array<float, kEq> eq {}; float glue = 0, warmth = 0, side = 1, gain = 0, level = -18; bool made = false;      // level: how loud the mix was that it was made for
    ChainSet with (float all, const std::array<float, kTools>& a) const { auto c = *this; for (auto& g : c.eq) g *= all * a[kToolEq]; c.glue = juce::jmin (1.2f, glue * all * a[kToolGlue]); c.warmth = juce::jmin (1.2f, warmth * all * a[kToolWarmth]); c.side = std::pow (side, all * a[kToolWidth]); c.gain = gain * all * a[kToolLoud]; return c; }
    juce::String write() const { if (! made) return {}; juce::String s; for (float g : eq) s << juce::String (g, 2) << " "; return s << juce::String (glue, 4) << " " << juce::String (warmth, 4) << " " << juce::String (side, 4) << " " << juce::String (gain, 3) << " " << juce::String (level, 2); }
    static ChainSet read (const juce::String& t) { ChainSet c; const auto a = juce::StringArray::fromTokens (t, " ", ""); if (a.size() != kEq + 5) return c; auto v = [&] (int i, float lo, float hi) { const float x = a[i].getFloatValue(); return std::isfinite (x) ? juce::jlimit (lo, hi, x) : lo; }; for (int i = 0; i < kEq; ++i) c.eq[(size_t) i] = v (i, -12, 12); c.glue = v (kEq, 0, 1); c.warmth = v (kEq + 1, 0, 1); c.side = v (kEq + 2, .25f, 2.5f); c.gain = v (kEq + 3, -16, 18); c.level = v (kEq + 4, -70, 0); c.made = true; return c; }
    bool operator== (const ChainSet& o) const { return eq == o.eq && glue == o.glue && warmth == o.warmth && side == o.side && gain == o.gain && level == o.level; }
};
class Chain
{
public:
    static constexpr float kCeiling = -1.0f; void prepare (double rate); void reset(); int latency() const { return look + 6; } void process (float* l, float* r, int n, const ChainSet&, bool on); static float eqResponse (const std::array<float, kEq>&, float hz, double rate = 48000); void settle (const ChainSet& s) { now = s; fresh = true; fade = 1; }
    float glueDb = 0, limitDb = 0;      // what is being taken away just now
private:
    struct Co { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; }; static Co band (int i, float dB, double rate); void coefficients(); struct Z { float a = 0, b = 0; };
    double sr = 48000; ChainSet now; bool fresh = true; Co co[kEq]; float made[kEq] {}; Z z[kEq][2]; float fade = 0; int tick = 0, look = 96;
    float hp = 0, env = 0, glueG = 0, u1[2] {}, sLow = 0; std::vector<float> dry[2], del[2], minG, box; int at = 0, gAt = 0; double boxSum = 0; float hist[2][12] {}; int hAt = 0; std::vector<int> dq; int dqA = 0, dqZ = 0; juce::int64 count = 0; float rel = 1;
};
}
