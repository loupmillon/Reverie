#include "PluginProcessor.h"
#include "PluginEditor.h"

ReverieProcessor::ReverieProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "REVERIE", reverie::createLayout())
{
    for (int i = 0; i < reverie::kNumSources; ++i)
        levels[(size_t) i] = state.getRawParameterValue (reverie::sourceId (i));
    master     = state.getRawParameterValue ("master_gain");
    space      = state.getRawParameterValue ("space");
    warmth     = state.getRawParameterValue ("warmth");
    brightness = state.getRawParameterValue ("brightness");
    drift      = state.getRawParameterValue ("drift");
}

reverie::EngineParams ReverieProcessor::readParameters() const noexcept
{
    reverie::EngineParams p;
    for (size_t i = 0; i < levels.size(); ++i) p.level[i] = levels[i]->load();
    p.masterDb = master->load();
    p.space = space->load();
    p.warmth = warmth->load();
    p.brightness = brightness->load();
    p.drift = drift->load();
    return p;
}

void ReverieProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, readParameters()); // seule zone qui alloue
    setLatencySamples (engine.getLatency());
}

bool ReverieProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ReverieProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2) { buffer.clear(); return; }
    // Le moteur travaille échantillon par échantillon : toute taille de bloc est acceptée.
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(), readParameters());
}

void ReverieProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void ReverieProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ReverieProcessor::createEditor() { return new ReverieEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverieProcessor(); }
