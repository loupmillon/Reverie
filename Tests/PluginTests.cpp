#include <JuceHeader.h>
#include <cstdio>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static int failures = 0;
static void check (bool ok, const char* message) { std::printf ("%s %s\n", ok ? "[OK]  " : "[FAIL]", message); if (! ok) ++failures; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    ReverieProcessor a;
    a.setPlayConfigDetails (0, 2, 48000, 512);
    a.prepareToPlay (48000, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    const auto run = [&] (int blocks) { float peak = 0; for (int i = 0; i < blocks; ++i) { a.processBlock (buffer, midi); peak = juce::jmax (peak, buffer.getMagnitude (0, 512)); } return peak; };

    check (a.getParameters().size() == 21, "21 parametres exposes");
    check (run (50) == 0.0f, "chargement silencieux");
    a.state.getParameter ("note_01_gain")->setValueNotifyingHost (0.8f);
    check (run (50) > 0.01f, "son sans MIDI ni transport");

    for (int i = 0; i < a.getParameters().size(); ++i)
        a.getParameters()[i]->setValueNotifyingHost (0.1f + 0.035f * (float) i);
    juce::MemoryBlock data;
    a.getStateInformation (data);
    ReverieProcessor b;
    b.setStateInformation (data.getData(), (int) data.getSize());
    bool same = true;
    for (int i = 0; i < a.getParameters().size(); ++i)
        same = same && std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1.0e-5f;
    check (same, "sauvegarde et restauration des 21 parametres");

    { std::unique_ptr<juce::AudioProcessorEditor> editor (b.createEditor()); }
    check (run (20) > 0.01f, "audio apres fermeture d'interface");

    if (argc > 1) // capture de l'interface
    {
        ReverieProcessor c;
        const float demo[] { 0.75f, 0.0f, 0.0f, 0.3f, 0.55f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.4f };
        for (int i = 0; i < 11; ++i) c.getParameters()[i]->setValueNotifyingHost (demo[i]);
        std::unique_ptr<juce::AudioProcessorEditor> editor (c.createEditor());
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        juce::File file (argv[1]); file.deleteFile();
        juce::FileOutputStream stream (file);
        juce::PNGImageFormat().writeImageToStream (image, stream);
    }
    return failures == 0 ? 0 : 1;
}
