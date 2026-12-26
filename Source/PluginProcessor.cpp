#include "PluginProcessor.h"
#include "PluginEditor.h"

ReverieProcessor::ReverieProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "REVERIE", reverie::createLayout())
{
    for (int i = 0; i < reverie::kNumSources; ++i)
        levels[(size_t) i] = state.getRawParameterValue (reverie::sourceId (i));
    for (int n = 0; n < reverie::kNumNotes; ++n)
        bends[(size_t) n] = state.getRawParameterValue (reverie::bendId (n));
    master     = state.getRawParameterValue ("master_gain");
    space      = state.getRawParameterValue ("space");
    warmth     = state.getRawParameterValue ("warmth");
    brightness = state.getRawParameterValue ("brightness");
    drift      = state.getRawParameterValue ("drift");
    scale      = state.getRawParameterValue ("scale");
    sound      = state.getRawParameterValue ("sound");
    octave     = state.getRawParameterValue ("octave");
}

reverie::EngineParams ReverieProcessor::readParameters() const noexcept
{
    reverie::EngineParams p;
    for (size_t i = 0; i < levels.size(); ++i) p.level[i] = levels[i]->load();
    for (size_t n = 0; n < bends.size(); ++n) p.bend[n] = bends[n]->load();
    p.masterDb = master->load();
    p.space = space->load();
    p.warmth = warmth->load();
    p.brightness = brightness->load();
    p.drift = drift->load();
    p.scale = juce::roundToInt (scale->load());
    p.sound = juce::roundToInt (sound->load());
    p.octave = juce::roundToInt (octave->load());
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
    scope.push (buffer.getReadPointer (0), buffer.getReadPointer (1), buffer.getNumSamples());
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
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            // Projets 1.0 et 1.1 : la tonique aiguë de la première rangée (note_08) est désormais note_09.
            for (const auto* suffix : { "_gain", "_micro_gain" })
            {
                auto old = tree.getChildWithProperty ("id", juce::String ("note_08") + suffix);
                if (! old.isValid()) continue;
                const juce::String id = juce::String ("note_09") + suffix;
                auto now = tree.getChildWithProperty ("id", id);
                if (now.isValid()) now.setProperty ("value", juce::jmax ((double) now["value"], (double) old["value"]), nullptr);
                else               old.setProperty ("id", id, nullptr);
            }
            state.replaceState (tree);
        }
}

juce::AudioProcessorEditor* ReverieProcessor::createEditor() { return new ReverieEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverieProcessor(); }
