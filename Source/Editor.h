#pragma once
#include "Scene.h"
namespace mi
{
/** Everything that is text or can be touched: a clear sheet over the picture, always 1440 x 900 of its own pixels. */
class Page : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    Page (Processor&, Scene&); void paint (juce::Graphics&) override; void step(); void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; juce::String getTooltip() override;
    enum Key { kName, kWave, kLoud, kMix, kRef, kSlider, kWindow, kAgain, kMatch, kOn, kBuild, kBack, kAll, kKeys, kTool = 100, kKnob = 110 }; juce::Rectangle<float> box (int k) const; bool plain = false, dropping = false; void open (const juce::File&); void redraw() { repaint(); }
    std::function<void (juce::PopupMenu&, juce::Rectangle<float>, std::function<void (int)>)> show;
private:
    void timerCallback() override { step(); } int keyAt (juce::Point<float>) const; void menu(); void choose(); void listenTo (float); juce::Font font (float px, int weight) const; float wide (const juce::String&, float px, int weight) const; void text (juce::Graphics&, const juce::String&, float x, float y, float w, float px, int weight, juce::Colour, juce::Justification = juce::Justification::left) const; void logo (juce::Graphics&, float x, float base, float px) const; void still (juce::Graphics&);
    void paintChain (juce::Graphics&); void picture (juce::Graphics&, int tool, juce::Rectangle<float>); bool chainView() const { return proc.chainOpen && mine.made; } bool shows (int key) const; juce::RangedAudioParameter* knob (int key) const; float amountOf (int key) const { return knob (key)->convertFrom0to1 (knob (key)->getValue()); } void press(); ChainSet mine; int builds = 0, beat = 0, tock = 0; float built = 0, back[kTools] { 100, 100, 100, 100, 100 }, glueH[100] {}, limH[100] {}, levH[100] {}, values[kTools + 2] {}; bool wasOpen = false; juce::String note; double noteTill = 0;
    struct Tag { int band = -1; float shown = 0, y = 0; }; void tags(); void paintTag (juce::Graphics&, int side); juce::Rectangle<float> tagBox (int side) const; void dirty (juce::Rectangle<float> r) { repaint (r.getSmallestIntegerContainer().expanded (3)); }
    Processor& proc; Scene& scene; juce::Typeface::Ptr face[3]; Report rep; int turning = 0; float bars[kBands] {}, alike = 0, offS = 226, radS = 226, listen = 0; Tag tag[2]; int over = -1; juce::String head, sub, info, loop; int waveId = -1; double playAt = -1; enum { none, slide, loopA, loopB, loopMove, turn } drag = none; double grab = 0, a0 = 0, b0 = 0; juce::RangedAudioParameter* held = nullptr; std::unique_ptr<juce::FileChooser> chooser;
};
class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::OpenGLRenderer
{
public:
    explicit Editor (Processor&); ~Editor() override; void resized() override; void paint (juce::Graphics& g) override { g.fillAll (page.plain ? juce::Colours::black : juce::Colours::transparentBlack); }
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; } void fileDragEnter (const juce::StringArray&, int, int) override { page.dropping = true; page.redraw(); } void fileDragExit (const juce::StringArray&) override { page.dropping = false; page.redraw(); } void filesDropped (const juce::StringArray& f, int, int) override { page.dropping = false; page.redraw(); if (! f.isEmpty()) page.open (juce::File (f[0])); }
    Processor& proc; Scene scene; Page page; juce::OpenGLContext context; std::atomic<float> quality { 1 };
private:
    void newOpenGLContextCreated() override; void renderOpenGL() override; void openGLContextClosing() override { scene.destroy(); } void giveUp(); struct Look : juce::LookAndFeel_V4 { Look(); juce::Typeface::Ptr f; juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override { return f; } juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (f).withPointHeight (15)); } } look; juce::TooltipWindow tips { this, 900 };
    std::atomic<bool> works { false }; double last = 0; float slow = 0; int frames = 0, calm = 0; struct Watch : juce::Timer { std::function<void()> f; void timerCallback() override { f(); } } watch;
};
}
