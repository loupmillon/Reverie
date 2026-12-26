#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/BendLever.h"
#include "ui/Knob.h"
#include "ui/Screen.h"
#include "ui/Wood.h"

class ReveriePanel final : public juce::Component
{
public:
    explicit ReveriePanel (ReverieProcessor&);
    ~ReveriePanel() override;
    static constexpr int width = 960, height = 690;

private:
    // Fond fixe : bois, façade, sérigraphie. Gardé en image pour que l'écran s'anime sans le redessiner.
    struct Backdrop final : juce::Component
    {
        explicit Backdrop (ReveriePanel& o) : owner (o) { setInterceptsMouseClicks (false, false); setOpaque (true); setBufferedToImage (true); }
        void paint (juce::Graphics& g) override { owner.paintBackdrop (g); }
        ReveriePanel& owner;
    };

    void allOff();
    void updateNotes();
    void shiftOctave (int delta);
    void nextFrame();
    void paintBackdrop (juce::Graphics&) const;
    juce::Point<float> noteCentre (int note) const;

    ReverieProcessor& processor;
    reverie::CustomLookAndFeel lookAndFeel;
    const juce::Image cheekL, cheekR, lip;
    Backdrop backdrop { *this };
    reverie::Screen screen;
    juce::OwnedArray<reverie::Knob> knobs; // d'abord les sources, dans l'ordre du moteur, puis les globaux
    juce::OwnedArray<reverie::BendLever> levers;
    int scale = reverie::kDefaultScale, octave = 0;
    juce::ComboBox scaleBox, soundBox;
    juce::TextButton allOffButton { "ALL OFF" }, octaveDown { "-1" }, octaveUp { "+1" };
    juce::Label octaveValue;
    std::unique_ptr<juce::ParameterAttachment> scaleLink, soundLink, octaveLink;
    double lastFrame = 0;
    juce::VBlankAttachment frames;
};

class ReverieEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ReverieEditor (ReverieProcessor&);
    void resized() override;

private:
    ReveriePanel panel;
};
