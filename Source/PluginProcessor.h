#pragma once
#include <JuceHeader.h>
#include "ParameterLayout.h"
#include "ScopeBuffer.h"

class ReverieProcessor final : public juce::AudioProcessor
{
public:
    ReverieProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                          { return true; }
    const juce::String getName() const override              { return "Reverie"; }
    bool acceptsMidi() const override                        { return true; }
    bool producesMidi() const override                       { return false; }
    double getTailLengthSeconds() const override             { return 14.0; }
    int getNumPrograms() override                            { return 1; }
    int getCurrentProgram() override                         { return 0; }
    void setCurrentProgram (int) override                    {}
    const juce::String getProgramName (int) override         { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    reverie::ScopeBuffer scope; // sortie audio, lue par l'écran

private:
    reverie::EngineParams readParameters() const noexcept;

    std::array<std::atomic<float>*, reverie::kNumSources> levels {};
    std::array<std::atomic<float>*, reverie::kNumNotes> bends {};
    std::atomic<float>* master, * space, * warmth, * brightness, * drift, * scale, * sound, * octave;
    reverie::DroneEngine engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverieProcessor)
};
