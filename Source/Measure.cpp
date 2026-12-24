#include "Measure.h"
#include <algorithm>
#include <cmath>
namespace mi
{
void Ruler::prepare (double rate)
{
    sr = rate; N = rate > 100000 ? 16384 : rate > 60000 ? 8192 : 4096; H = N / 2; at = since = 0; rl.assign ((size_t) N, 0); rr = rl; work.assign ((size_t) N * 2, 0); fft = std::make_unique<juce::dsp::FFT> ((int) std::lround (std::log2 (N))); win.resize ((size_t) N); double e = 0; for (int i = 0; i < N; ++i) { win[(size_t) i] = (float) (.5 - .5 * std::cos (2 * juce::MathConstants<double>::pi * i / N)); e += win[(size_t) i] * win[(size_t) i]; } for (auto& w : win) w /= (float) std::sqrt (e * N / 2);
    const double bin = rate / N; for (int t = 0; t < kTones; ++t) { const double f0 = kLow * std::pow (kHigh / kLow, (double) t / kTones), f1 = kLow * std::pow (kHigh / kLow, (double) (t + 1) / kTones); bins[(size_t) t].clear(); for (int b = juce::jmax (1, (int) std::floor (f0 / bin)); b <= juce::jmin (N / 2, (int) std::ceil (f1 / bin)); ++b) { const double w = std::min (f1, (b + .5) * bin) - std::max (f0, (b - .5) * bin); if (w > 0) bins[(size_t) t].push_back ({ b, (float) (w / bin) }); } }
    // the K weighting, for any sample rate
    { const double f0 = 1681.974450955533, G = 3.999843853973347, Q = .7071752369554196, K = std::tan (juce::MathConstants<double>::pi * f0 / rate), Vh = std::pow (10.0, G / 20), Vb = std::pow (Vh, .4996667741545416), a0 = 1 + K / Q + K * K; shelf = {}; shelf.b0 = (Vh + Vb * K / Q + K * K) / a0; shelf.b1 = 2 * (K * K - Vh) / a0; shelf.b2 = (Vh - Vb * K / Q + K * K) / a0; shelf.a1 = 2 * (K * K - 1) / a0; shelf.a2 = (1 - K / Q + K * K) / a0; }
    { const double f0 = 38.13547087602444, Q = .5003270373238773, K = std::tan (juce::MathConstants<double>::pi * f0 / rate), a0 = 1 + K / Q + K * K; high = {}; high.b0 = 1; high.b1 = -2; high.b2 = 1; high.a1 = 2 * (K * K - 1) / a0; high.a2 = (1 - K / Q + K * K) / a0; } sm = ss = sk = 0; pk = 0;
}
bool Ruler::put (float l, float r)
{
    rl[(size_t) at] = l; rr[(size_t) at] = r; at = at + 1 == N ? 0 : at + 1; const double a = high.go (shelf.go (l, 0), 0), b = high.go (shelf.go (r, 1), 1), m = (l + r) * .5, s = (l - r) * .5; sk += a * a + b * b; sm += m * m; ss += s * s; pk = std::max (pk, std::max (std::abs (l), std::abs (r))); if (++since < H) return false; finish(); since = 0; return true;
}
void Ruler::finish()
{
    frame.k = (float) (sk / H); frame.mid = (float) (sm / H); frame.side = (float) (ss / H); frame.peak = pk; sk = sm = ss = 0; pk = 0; frame.tone.fill (0);
    for (int c = 0; c < 2; ++c) { const auto& x = c ? rr : rl; for (int i = 0; i < N; ++i) { int j = at + i; if (j >= N) j -= N; work[(size_t) i] = x[(size_t) j] * win[(size_t) i]; } std::fill (work.begin() + N, work.end(), 0.0f); fft->performRealOnlyForwardTransform (work.data(), true); for (size_t t = 0; t < kTones; ++t) for (auto [b, w] : bins[t]) frame.tone[t] += w * (work[(size_t) b * 2] * work[(size_t) b * 2] + work[(size_t) b * 2 + 1] * work[(size_t) b * 2 + 1]); }
}
static float lufsOf (double k) { return (float) (-.691 + 10 * std::log10 (k + 1e-12)); }
Summary Ruler::sum (const Frame* f, size_t n)
{
    Summary s; double k = 0; int c = 0; for (size_t i = 0; i < n; ++i) if (lufsOf (f[i].k) > -70) { k += f[i].k; ++c; } if (c == 0) return s; const float gate = std::max (-70.0f, lufsOf (k / c) - 10); k = 0; double m = 0, d = 0; std::array<double, kTones> t {}; std::vector<float> pk;
    for (size_t i = 0; i < n; ++i) if (lufsOf (f[i].k) > gate) { k += f[i].k; m += f[i].mid; d += f[i].side; for (size_t j = 0; j < kTones; ++j) t[j] += f[i].tone[j]; pk.push_back (f[i].peak * f[i].peak); ++s.frames; } if (s.frames == 0) return s;
    s.lufs = lufsOf (k / s.frames); const double rm = std::sqrt (m), rd = std::sqrt (d); s.width = (float) (200 * rd / (rm + rd + 1e-9)); s.width = std::min (100.0f, s.width); const size_t top = std::max ((size_t) 1, pk.size() / 8); std::partial_sort (pk.begin(), pk.begin() + (long) top, pk.end(), std::greater<float>()); double p = 0; for (size_t i = 0; i < top; ++i) p += pk[i]; s.punch = (float) (10 * std::log10 (p / (double) top + 1e-12)) - s.lufs;
    std::array<double, kBands> b {}; for (size_t j = 0; j < kTones; ++j) { const double v = t[j] / s.frames; s.tone[j] = (float) (10 * std::log10 (v + 1e-13)); const double f0 = kLow * std::pow (kHigh / kLow, (double) j / kTones), f1 = kLow * std::pow (kHigh / kLow, (double) (j + 1) / kTones); for (int q = 0; q < kBands; ++q) { const double w = std::log (std::min (f1, (double) bandEdge (q + 1)) / std::max (f0, (double) bandEdge (q))) / std::log (f1 / f0); if (w > 0) b[(size_t) q] += v * w; } } for (size_t q = 0; q < kBands; ++q) s.band[q] = (float) (10 * std::log10 (b[q] + 1e-13)); return s;
}
// ---------------------------------------------------------------- the verdict, in words
float Report::likeness (const std::array<float, kBands>& b, float w, float p) { float s = 0; for (int i = 0; i < kBands; ++i) { const float v = std::min (14.0f, std::abs (b[(size_t) i])); s += v * v * (i == 0 || i == 5 ? .8f : 1.1f) / kBands; } s = std::sqrt (s); return juce::jlimit (0.0f, 100.0f, 100 - s * 9 - std::abs (w) * .35f - std::min (8.0f, std::abs (p)) * 2.4f); }
static juce::String dB (float v) { v = std::abs (v); return (v >= 2.95f || std::abs (v - std::round (v)) < .15f ? juce::String (juce::roundToInt (v)) : juce::String (v, 1)) + " dB"; }
struct Point { float weight; juce::String head, tail; };
static std::vector<Point> points (const Report& r)
{
    std::vector<Point> p; static const char* who[] { "sub bass", "bass", "low mids", "mids", "presence", "highs" }; static const bool many[] { false, false, true, true, false, true };
    for (size_t i = 0; i < kBands; ++i) if (const float v = r.band[i]; std::abs (v) >= .95f) { const juce::String s = juce::String (who[i]) + (many[i] ? " are " : " is ") + dB (v) + (v > 0 ? " louder" : " quieter"); p.push_back ({ std::abs (v) * (i == 0 || i == 5 ? .8f : 1.0f), "Your " + s + ".", "the " + s }); }
    if (const float w = r.mixWidth - r.refWidth; std::abs (w) >= 7) p.push_back ({ std::abs (w) * .11f, w < 0 ? "Your mix is narrower." : "Your mix is wider.", juce::String ("the mix is ") + (w < 0 ? "narrower" : "wider") }); if (const float q = r.mixPunch - r.refPunch; std::abs (q) >= 1.2f) p.push_back ({ std::abs (q) * .8f, q < 0 ? "Your mix is flatter." : "Your mix has more punch.", juce::String ("the mix ") + (q < 0 ? "has less punch" : "has more punch") });
    std::sort (p.begin(), p.end(), [] (const Point& a, const Point& b) { return a.weight > b.weight; }); return p;
}
juce::String Report::headline() const { if (trouble.isNotEmpty()) return trouble; if (loading) return "Listening to your reference."; if (! hasRef) return "Drop in a song you love."; if (! hasMix) return "Now play your mix."; const auto p = points (*this); return p.empty() ? juce::String ("Your mix matches.") : p[0].head; }
juce::String Report::advice() const
{
    if (trouble.isNotEmpty()) return "WAV, AIFF, FLAC, MP3 and OGG work."; if (loading) return "This takes a few seconds."; if (! hasRef) return "Mirror plays it as loud as your mix and tells you in words what is different."; if (! hasMix) return "Start your song in the DAW. The first verdict comes after a second."; const auto p = points (*this); if (p.empty()) return "The two circles have become one."; if (p.size() == 1) return "Everything else is close to the reference."; auto s = p[1].tail; s = s.substring (0, 1).toUpperCase() + s.substring (1); if (p.size() > 2) s << ", and " << p[2].tail; return s + ".";
}
}
