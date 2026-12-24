#include "Engine.h"
#include <cmath>
namespace mi
{
Engine::Engine() : Thread ("Mirror") { fm.registerBasicFormats(); for (auto& x : f) x.assign ((size_t) fifo.getTotalSize(), 0); ringM.assign (2048, 0); ringR = ringM; sw.assign (4096, 0); tmp.assign (4096, 0); ruler.prepare (sr); }
Engine::~Engine() { stopThread (10000); }
juce::File Engine::shelf() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mirror").getChildFile ("References"); }
juce::File Engine::keep (const juce::File& x)
{
    const auto d = shelf(); if (! x.existsAsFile() || x.isAChildOf (d)) return x; if (! d.createDirectory()) return x; auto t = d.getChildFile (x.getFileName()); for (int i = 2; t.existsAsFile() && t.getSize() != x.getSize() && i < 100; ++i) t = d.getChildFile (x.getFileNameWithoutExtension() + " " + juce::String (i) + x.getFileExtension()); if (! t.existsAsFile() && ! x.copyFileTo (t)) { t.deleteFile(); return x; } return t;
}
void Engine::prepare (double rate, int) { const bool other = std::abs (rate - sr) > 1; sr = rate; if (other) rateNew = true; if (threaded && ! isThreadRunning()) startThread (juce::Thread::Priority::low); else notify(); }
void Engine::open (const juce::File& x, bool keepLoop) { { const juce::ScopedLock sl (lock); wanted = x; rep.loading = true; rep.trouble = {}; } wantKeep = keepLoop; rep_loading = true; want = true; notify(); }
void Engine::drop() { { const juce::SpinLock::ScopedLockType sl (refLock); ref = nullptr; } const juce::ScopedLock sl (lock); source = juce::File(); const int id = rep.waveId; rep = {}; rep.waveId = id + 1; refSum = {}; tM = tR = 1; }
void Engine::setLoop (double a, double b) { la = juce::jmax (0.0, a); lb = b; loopNew = true; { const juce::ScopedLock sl (lock); rep.loopA = la; rep.loopB = lb; } notify(); }
void Engine::again() { wantAgain = true; notify(); }
// ---------------------------------------------------------------- the audio thread
void Engine::process (float* l, float* r, int n, const Settings& s, const Clock& c, bool untouched)
{
    window = s.window; std::shared_ptr<Ref> now; { const juce::SpinLock::ScopedTryLockType sl (refLock); if (sl.isLocked()) held = ref; now = held; } if (untouched) return;      // a bounce
    const bool run = c.known ? c.playing : true; const float to = now ? s.listen : 0, kg = 1 - std::exp (-1.0f / (float) (.25 * sr)), kl = 1 - std::exp (-1.0f / (float) (.012 * sr)), gm = s.match && now ? tM.load() : 1, gr = s.match ? tR.load() : 1; double at = 0, A = la, L = 0; const double rr = now ? now->rate / sr : 1; if (now) { const double len = now->seconds(); A = juce::jlimit (0.0, juce::jmax (0.0, len - .1), A); L = juce::jlimit (.1, len - A, lb - A); at = c.known ? c.seconds : freeAt; at = std::fmod (at, L); if (at < 0) at += L; }
    int s1, n1, s2, n2; const int space = fifo.getFreeSpace(); const bool push = run && space > n; if (push) fifo.prepareToWrite (n, s1, n1, s2, n2); else s1 = n1 = s2 = n2 = 0;
    for (int i = 0; i < n; ++i)
    {
        float a = 0, b = 0; if (now && run) { const double p = (A + at) * now->rate + 1e-3; const int k = (int) p, N = now->b.getNumSamples(); if (k + 1 < N) { const float q = rr == 1.0 ? 0.0f : (float) (p - k); const float *x = now->b.getReadPointer (0), *y = now->b.getReadPointer (1); a = x[k] + (x[k + 1] - x[k]) * q; b = y[k] + (y[k + 1] - y[k]) * q; } const float e = (float) juce::jmin (1.0, at / .008, (L - at) / .008); a *= e; b *= e; at += 1 / sr; if (at >= L) at -= L; }
        if (push) { const int w = i < n1 ? s1 + i : s2 + i - n1; f[0][(size_t) w] = l[i]; f[1][(size_t) w] = r[i]; f[2][(size_t) w] = a; f[3][(size_t) w] = b; }
        gM += (gm - gM) * kg; gR += (gr - gR) * kg; mixT += (to - mixT) * kl; if (std::abs (gM - gm) < 1e-5f) gM = gm; if (std::abs (gR - gr) < 1e-5f) gR = gr; if (std::abs (mixT - to) < 1e-4f) mixT = to;
        if (mixT > 0 || gM != 1) { const float u = mixT <= 0 ? 1.0f : mixT >= 1 ? 0.0f : std::cos (mixT * 1.5707963f), v = mixT <= 0 ? 0.0f : mixT >= 1 ? 1.0f : std::sin (mixT * 1.5707963f); l[i] = l[i] * gM * u + a * gR * v; r[i] = r[i] * gM * u + b * gR * v; }
    }
    if (push) fifo.finishedWrite (n); freeAt = c.known ? 0 : at; live.running = run; live.listen = mixT; if (now) live.refAt = A + at;
}
// ---------------------------------------------------------------- the thread that listens
void Engine::run() { while (! threadShouldExit()) { work(); wait (8); } }
void Engine::work()
{
    if (rateNew.exchange (false)) { ruler.prepare (sr); frames.clear(); all.clear(); loudest = -100; settled = false; } if (want.exchange (false)) load(); if (wantAgain.exchange (false)) { frames.clear(); all.clear(); loudest = -100; settled = false; judged = 0; judge(); } if (loopNew.exchange (false)) { sumRef(); judge(); }
    int todo = fifo.getNumReady(); float b[4][512]; while (todo > 0) { const int n = juce::jmin (512, todo); int s1, n1, s2, n2; fifo.prepareToRead (n, s1, n1, s2, n2); for (int c = 0; c < 4; ++c) { std::copy_n (f[c].begin() + s1, n1, b[c]); std::copy_n (f[c].begin() + s2, n2, b[c] + n1); } fifo.finishedRead (n1 + n2); todo -= n;
        ruler.feed (b[0], b[1], n, [this] (const Frame& x) { frames.push_back (x); const size_t keepN = (size_t) (10 / ruler.secondsPerFrame()); while (frames.size() > keepN) frames.pop_front(); if (all.size() < 40000) all.push_back (x); judged = 1; });
        for (int i = 0; i < n; ++i) { ringM[(size_t) liveAt] = (b[0][i] + b[1][i]) * .5f; ringR[(size_t) liveAt] = (b[2][i] + b[3][i]) * .5f; liveAt = (liveAt + 1) & 2047; if ((liveAt & 1023) == 0) { spectrum (ringM, live.mix, live.mixLevel); spectrum (ringR, live.ref, live.refLevel); } } }
    if (judged) { judged = 0; judge(); }
}
void Engine::spectrum (std::vector<float>& ring, std::atomic<float>* to, std::atomic<float>& level)
{
    if (sw[1] == 0) for (int i = 0; i < 2048; ++i) sw[(size_t) i] = .5f - .5f * std::cos (6.2831853f * (float) (i + 1) / 2049); double e = 0; for (int i = 0; i < 2048; ++i) { const float x = ring[(size_t) ((liveAt + i) & 2047)]; e += x * x; tmp[(size_t) i] = x * sw[(size_t) i]; } std::fill (tmp.begin() + 2048, tmp.end(), 0.0f); small.performFrequencyOnlyForwardTransform (tmp.data()); level = (float) std::sqrt (e / 2048);
    for (int b = 0; b < kLive; ++b) { const double f0 = 30 * std::pow (500.0, (double) b / kLive), f1 = 30 * std::pow (500.0, (double) (b + 1) / kLive); const int a = juce::jmax (1, (int) (f0 * 2048 / sr)), z = juce::jmax (a + 1, (int) std::ceil (f1 * 2048 / sr)); float v = 0; for (int i = a; i < z && i < 1024; ++i) v = juce::jmax (v, tmp[(size_t) i]); to[b] = juce::jlimit (0.0f, 1.0f, (20 * std::log10 (v / 512 + 1e-6f) + 58 + (float) b * .55f) / 54); }
}
void Engine::load()
{
    juce::File x; { const juce::ScopedLock sl (lock); x = wanted; } auto fail = [&] (const juce::String& t) { const juce::ScopedLock sl (lock); rep.loading = false; rep.trouble = t; rep_loading = false; }; if (! x.existsAsFile()) { fail ("The reference file is gone."); return; } std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (x)); if (! rd || rd->sampleRate < 8000 || rd->lengthInSamples < (juce::int64) rd->sampleRate) { fail ("This file cannot be read."); return; }
    auto q = std::make_shared<Ref>(); q->rate = rd->sampleRate; const int n = (int) juce::jmin (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 900)); q->b.setSize (2, n); q->b.clear(); rd->read (&q->b, 0, n, 0, true, true); if (rd->numChannels == 1) q->b.copyFrom (1, 0, q->b, 0, 0, n); if (threadShouldExit()) return; if (want.load()) return;
    if (std::abs (q->rate - sr) > 1) { const double ratio = q->rate / sr; const int m = (int) (n / ratio) - 8; juce::AudioBuffer<float> z (2, juce::jmax (1, m)); for (int c = 0; c < 2; ++c) { if (ratio > 1.01) { const auto co = juce::dsp::FilterDesign<float>::designIIRLowpassHighOrderButterworthMethod ((float) (sr * .46), q->rate, 8); for (const auto& k : co) { juce::dsp::IIR::Filter<float> flt (k); auto* d = q->b.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] = flt.processSample (d[i]); } } juce::WindowedSincInterpolator w; w.process (ratio, q->b.getReadPointer (c), z.getWritePointer (c), z.getNumSamples(), n, 0); } q->b = std::move (z); q->rate = sr; }
    Ruler m; m.prepare (q->rate); q->spf = m.secondsPerFrame(); m.feed (q->b.getReadPointer (0), q->b.getReadPointer (1), q->b.getNumSamples(), [&] (const Frame& fr) { q->frames.push_back (fr); }); const int N = q->b.getNumSamples(); float top = .01f; for (int i = 0; i < 360; ++i) { double e = 0; const int a = (int) ((juce::int64) N * i / 360), z = (int) ((juce::int64) N * (i + 1) / 360); for (int k = a; k < z; k += 5) { const float v = q->b.getSample (0, k) + q->b.getSample (1, k); e += v * v; } q->wave[(size_t) i] = (float) std::sqrt (e * 5 / juce::jmax (1, z - a)); top = juce::jmax (top, q->wave[(size_t) i]); } for (auto& v : q->wave) v /= top;
    const double len = q->seconds(); if (! wantKeep.load() || lb <= la || la >= len)
    {   // the loudest half minute, which is mostly the chorus
        const size_t w = juce::jmin (q->frames.size(), (size_t) (28 / q->spf)); double s = 0, best = -1; size_t at = 0; for (size_t i = 0; i < q->frames.size(); ++i) { s += q->frames[i].k; if (i >= w) s -= q->frames[i - w].k; if (i + 1 >= w && s > best * 1.002) { best = s; at = i + 1 - w; } } la = (double) at * q->spf; lb = juce::jmin (len, la + (double) w * q->spf);
    }
    lb = juce::jmin (lb.load(), len); { const juce::SpinLock::ScopedLockType sl (refLock); ref = q; } { const juce::ScopedLock sl (lock); source = x; rep.loading = false; rep.trouble = {}; rep.hasRef = true; rep.refName = x.getFileNameWithoutExtension(); rep.length = len; rep.wave = q->wave; rep.waveId = ++waveId; rep.loopA = la; rep.loopB = lb; } sumRef(); judge(); rep_loading = false;
}
void Engine::sumRef() { std::shared_ptr<Ref> q; { const juce::SpinLock::ScopedLockType sl (refLock); q = ref; } if (! q || q->frames.empty()) return; const size_t a = juce::jmin (q->frames.size() - 1, (size_t) (la / q->spf)), z = juce::jlimit (a + 1, q->frames.size(), (size_t) std::ceil (lb / q->spf)); refSum = Ruler::sum (q->frames.data() + a, z - a); const size_t w = (size_t) (10 / q->spf), st = juce::jmax ((size_t) 1, (size_t) (1 / q->spf)); refLoud = refSum.lufs; if (z - a > w) { refLoud = -100; for (size_t i = a; i + w <= z; i += st) refLoud = juce::jmax (refLoud, Ruler::sum (q->frames.data() + i, w).lufs); } }      // both sides are judged by their loudest ten seconds
void Engine::judge()
{
    std::vector<Frame> v (frames.begin(), frames.end()); const auto ten = Ruler::sum (v.data(), v.size()); if (ten.ok()) { if (v.size() * ruler.secondsPerFrame() > 5) { loudest = settled ? juce::jmax (loudest, ten.lufs) : ten.lufs; settled = true; } else if (! settled) loudest = ten.lufs; } const auto m = window.load() == 1 ? Ruler::sum (all.data(), all.size()) : ten; const juce::ScopedLock sl (lock); rep.hasMix = m.ok(); rep.mixLufs = loudest; rep.refLufs = refLoud; if (! rep.hasRef || ! refSum.ok() || loudest < -60) { tM = tR = 1; rep.gain = 0; return; }
    const float d = refLoud - loudest; rep.gain = d; tM = d < 0 ? juce::Decibels::decibelsToGain (d) : 1.0f; tR = d > 0 ? juce::Decibels::decibelsToGain (-d) : 1.0f; if (! m.ok()) return;
    // the balance of the tones: what is different after the overall level is taken away
    std::vector<float> all64; for (size_t i = 8; i < 60; ++i) all64.push_back (m.tone[i] - refSum.tone[i]); std::nth_element (all64.begin(), all64.begin() + 26, all64.end()); const float off = all64[26]; for (size_t i = 0; i < kBands; ++i) rep.band[i] = juce::jlimit (-24.0f, 24.0f, m.band[i] - refSum.band[i] - off); for (size_t i = 0; i < kTones; ++i) rep.tone[i] = juce::jlimit (-24.0f, 24.0f, m.tone[i] - refSum.tone[i] - off); rep.mixWidth = m.width; rep.refWidth = refSum.width; rep.mixPunch = m.punch; rep.refPunch = refSum.punch; rep.alike = Report::likeness (rep.band, m.width - refSum.width, m.punch - refSum.punch);
}
}
