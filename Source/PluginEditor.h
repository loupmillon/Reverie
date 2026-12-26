#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/EndlessKnob.h"

class ReveriePanel final : public juce::Component
{
public:
    explicit ReveriePanel (ReverieProcessor&);
    ~ReveriePanel() override;
    void paint (juce::Graphics&) override;
    static constexpr int width = 900, height = 600;

private:
    void allOff();

    ReverieProcessor& processor;
    reverie::CustomLookAndFeel lookAndFeel;
    juce::OwnedArray<reverie::EndlessKnob> knobs;
    juce::TextButton allOffButton { "ALL OFF" };
};

class ReverieEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ReverieEditor (ReverieProcessor&);
    void resized() override;

private:
    ReveriePanel panel;
};
