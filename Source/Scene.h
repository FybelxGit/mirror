// The picture: two lenses, one for the mix and one for the reference. Their rims are frequency scales, light fibres grow where one side has more, and the
// closer the two sound, the closer they stand, until there is only one. Everything is a model in space, drawn on the graphics card.
#pragma once
#include <juce_opengl/juce_opengl.h>
#include "Processor.h"
#include <map>
namespace mi
{
constexpr float kW = 1440, kH = 900, kCy = 415, kUnit = 226;
class Scene
{
public:
    explicit Scene (Processor&); bool create(); void destroy(); juce::String trouble() const { return error; }
    void draw (int w, int h, float dt, unsigned target, float quality = 1);
    std::atomic<float> mx { 0 }, my { 0 }; std::atomic<int> over { -1 }, bang { 0 };       // from the window
    std::atomic<float> off { 226 }, rad { 226 }, alike { 0 }, sure { 0 };                    // to the window, in its pixels
private:
    struct Prog { unsigned p = 0; std::map<std::string, int> u; int operator[] (const char* n); }; struct Mesh { unsigned v = 0; int n = 0; };
    Prog make (const char* vs, const char* fs); Mesh lathe (const std::vector<std::array<float, 2>>& profile, int around); void lathes(); void size (int w, int h); void common (Prog&); void models (int side, bool light); void full (Prog&, unsigned target, int w, int h); void feel (float dt); void tex (Prog&, const char*, unsigned, int);
    Processor& proc; juce::String error; bool made = false; Prog pFibre, pMetal, pRim, pGlass, pDust, pDown, pBlur, pOut, pCopy; Mesh mRing, mRim, mDome, mEl[2]; std::vector<unsigned> bufs; unsigned vNone = 0, vFibre = 0, tData = 0;
    unsigned fMs = 0, cMs = 0, dMs = 0, fA[3] {}, tA[3] {}, fB[2][5] {}, tB[2][5] {}; int W = 0, H = 0;
    std::array<float, 9> R {}; float t = 0, sep = 1.0f, radius = 1, tone[64] {}, live[2][32] {}, kick[2] {}, slow[2] {}, flow[2] {}, wave[2] { 9, 9 }, there[2] {}, hear[2] { 1, 1 }, px = 0, py = 0, burst = 0; int banged = 0, strands = 0;
};
}
