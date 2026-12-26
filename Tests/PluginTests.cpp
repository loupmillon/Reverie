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

    {
        using L = reverie::BendLever;
        check (L::magnetised (95) == 100 && L::magnetised (105) == 100 && L::magnetised (-96) == -100 && L::magnetised (196) == 200
               && L::magnetised (3) == 0 && L::magnetised (94) == 94 && L::magnetised (106) == 106 && L::magnetised (-50) == -50,
               "leviers aimantes a 5 cents de 0, 100 et 200, libres ailleurs");
    }
    check (a.getParameters().size() == 50, "50 parametres exposes");
    check (run (50) == 0.0f, "chargement silencieux");
    a.state.getParameter ("note_01_gain")->setValueNotifyingHost (0.8f);
    check (run (50) > 0.01f, "son sans MIDI ni transport");

    for (int i = 0; i < a.getParameters().size(); ++i)
        a.getParameters()[i]->setValueNotifyingHost (0.05f + 0.019f * (float) i);
    juce::MemoryBlock data;
    a.getStateInformation (data);
    ReverieProcessor b;
    b.setStateInformation (data.getData(), (int) data.getSize());
    bool same = true;
    for (int i = 0; i < a.getParameters().size(); ++i)
        same = same && std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1.0e-5f;
    check (same, "sauvegarde et restauration des 50 parametres");

    // Projet enregistré avec la 1.0 : huit notes, D4 portant le numéro 08
    {
        juce::ValueTree old ("REVERIE");
        const auto put = [&old] (const juce::String& id, double v)
        {
            old.appendChild (juce::ValueTree ("PARAM", { { "id", id }, { "value", v } }), nullptr);
        };
        put ("note_01_gain", 0.7); put ("note_08_gain", 0.6); put ("note_08_micro_gain", 0.4); put ("space", 0.9);
        juce::MemoryBlock block;
        juce::AudioProcessor::copyXmlToBinary (*old.createXml(), block);
        ReverieProcessor c;
        c.state.getParameter ("scale")->setValueNotifyingHost (1.0f);
        c.state.getParameter ("note_01_bend")->setValueNotifyingHost (1.0f);
        c.setStateInformation (block.getData(), (int) block.getSize());
        const auto is = [&c] (const char* id, float v) { return std::abs (c.state.getRawParameterValue (id)->load() - v) < 1.0e-4f; };
        check (is ("note_01_gain", 0.7f) && is ("note_09_gain", 0.6f) && is ("note_09_micro_gain", 0.4f) && is ("space", 0.9f)
               && is ("note_02_gain", 0) && is ("note_10_gain", 0) && is ("note_01_bend", 0)
               && is ("scale", (float) reverie::kDefaultScale) && is ("sound", 0) && is ("octave", 0),
               "un projet 1.0 se rouvre avec les memes notes, en re mineur, son Reverie");
    }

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
