#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/BendLever.h"
#include "ui/Knob.h"

class ReveriePanel final : public juce::Component
{
public:
    explicit ReveriePanel (ReverieProcessor&);
    ~ReveriePanel() override;
    void paint (juce::Graphics&) override;
    static constexpr int width = 900, height = 600;

private:
    void allOff();
    void applyScale (int newScale);
    juce::Point<float> noteCentre (int note) const;

    ReverieProcessor& processor;
    reverie::CustomLookAndFeel lookAndFeel;
    juce::OwnedArray<reverie::Knob> knobs; // d'abord les sources, dans l'ordre du moteur, puis les globaux
    juce::OwnedArray<reverie::BendLever> levers;
    int scale = reverie::kDefaultScale;
    juce::ComboBox scaleBox, soundBox;
    juce::TextButton allOffButton { "ALL OFF" };
    std::unique_ptr<juce::ComboBoxParameterAttachment> scaleMenu, soundMenu;
    std::unique_ptr<juce::ParameterAttachment> scaleListener;
};

class ReverieEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ReverieEditor (ReverieProcessor&);
    void resized() override;

private:
    ReveriePanel panel;
};
