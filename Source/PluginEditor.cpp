#include "PluginEditor.h"

using namespace reverie;

namespace
{
constexpr const char* globalIds[] { "master_gain", "space", "warmth", "brightness", "drift" };
constexpr const char* globalNames[] { "Master", "Space", "Warmth", "Brightness", "Drift" };
struct MenuEntry { const char* family; const char* title; };
constexpr MenuEntry menuFamilies[] { { "ORIGINE", "Origine" }, { "KEYS", "Keys" }, { "ROND", "Rond" }, { "|", "" }, { "LEAD", "Lead" }, { "TEXTURE", "Texture" }, { "|", "" },
                                     { "ANALOGIQUE", "Analogique" }, { "TRANCHANT", "Tranchant" }, { "|", "" }, { "PLANANT", "Planant" }, { "CRÉATIF", "Créatif" } }; // | : nouvelle colonne
constexpr float cheek = 36;                                         // joues en bois, dans l'image de la façade
constexpr float globalY = 590;
constexpr float rowTop[kNumRows] { 142, 346 };                      // haut de chaque rangée
constexpr float microY = 24, blackY = 102, whiteY = 138;            // centres, depuis le haut de la rangée
constexpr float firstX = 116, columnWidth = 117;                    // même écart entre toutes les notes
float globalX (int i) { return 116.0f + (float) i * 104.0f; }
}

ReveriePanel::ReveriePanel (ReverieProcessor& p)
    : processor (p),
      screen (p),
      frames (this, [this] { nextFrame(); })
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    addAndMakeVisible (backdrop);
    addAndMakeVisible (screen);
    screen.setBounds (331, 23, 298, 86);

    const auto add = [this] (const juce::String& id, Knob::Style style, const juce::String& label)
    {
        auto* k = knobs.add (new Knob (*processor.state.getParameter (id), style, label));
        addAndMakeVisible (k);
        return k;
    };
    for (int i = 0; i < kNumSources; ++i) add (sourceId (i), Knob::Style::micro, {});
    for (int i = 0; i < 5; ++i) add (globalIds[i], Knob::Style::global, globalNames[i])->placeAt ({ globalX (i), globalY });
    for (int n = 0; n < kNumNotes; ++n)
    {
        auto* lever = levers.add (new BendLever (*processor.state.getParameter (bendId (n))));
        lever->onReadout = [knob = knobs[2 * n]] (const juce::String& text) { knob->setReadout (text); };
        addAndMakeVisible (lever);
    }

    // GAMME : une colonne mineure, une colonne majeure
    auto& scaleRoot = *scaleBox.getRootMenu();
    for (int i = 0; i < kNumScales; ++i)
    {
        if (i == 0 || kScales[(size_t) i].minor != kScales[(size_t) i - 1].minor)
        {
            if (i > 0) scaleRoot.addColumnBreak();
            scaleRoot.addSectionHeader (kScales[(size_t) i].minor ? "Mineures" : "Majeures");
        }
        scaleRoot.addItem (i + 1, juce::String::fromUTF8 (kScales[(size_t) i].name));
    }
    // SON : par famille ; l'identifiant reste le numéro du son, quel que soit l'ordre du menu
    auto& soundRoot = *soundBox.getRootMenu();
    for (const auto& entry : menuFamilies)
    {
        const auto family = juce::String::fromUTF8 (entry.family);
        if (family == "|") { soundRoot.addColumnBreak(); continue; }
        soundRoot.addSectionHeader (juce::String::fromUTF8 (entry.title));
        for (int i = 0; i < kNumSounds; ++i)
            if (family == juce::String::fromUTF8 (kSounds[(size_t) i].family))
                soundRoot.addItem (i + 1, juce::String::fromUTF8 (kSounds[(size_t) i].name));
    }

    const auto link = [this] (const char* id, juce::ComboBox& box, std::function<void()> changed)
    {
        auto a = std::make_unique<juce::ParameterAttachment> (*processor.state.getParameter (id), [&box, changed] (float v)
        {
            box.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification);
            if (changed) changed();
        });
        box.onChange = [&box, raw = a.get()] { if (const int item = box.getSelectedId(); item > 0) raw->setValueAsCompleteGesture ((float) (item - 1)); };
        a->sendInitialUpdate();
        return a;
    };
    addAndMakeVisible (soundBox); soundBox.setBounds (694, 30, 200, 26); soundBox.setTitle ("SON");
    addAndMakeVisible (scaleBox); scaleBox.setBounds (694, 84, 200, 26); scaleBox.setTitle ("GAMME");
    soundBox.setScrollWheelEnabled (true);
    soundLink = link ("sound", soundBox, nullptr);
    scaleLink = link ("scale", scaleBox, [this] { updateNotes(); });

    for (auto* b : { &octaveDown, &octaveUp, &allOffButton }) addAndMakeVisible (b);
    octaveDown.placeAt ({ 648, (int) globalY - 2 }); octaveUp.placeAt ({ 728, (int) globalY - 2 }); allOffButton.placeAt ({ 828, (int) globalY - 2 });
    addAndMakeVisible (octaveValue); octaveValue.setBounds (669, (int) globalY - 17, 38, 30);
    octaveValue.setJustificationType (juce::Justification::centred);
    octaveValue.setFont (labelFont (18.0f, true));
    octaveValue.setColour (juce::Label::textColourId, colours::amber);
    octaveValue.setBorderSize ({});
    octaveDown.onClick = [this] { shiftOctave (-1); };
    octaveUp.onClick   = [this] { shiftOctave (1); };
    octaveLink = std::make_unique<juce::ParameterAttachment> (*processor.state.getParameter ("octave"), [this] (float) { updateNotes(); });

    allOffButton.onClick = [this] { screen.allOff(); allOff(); };

    updateNotes();
    setSize (width, height);
    backdrop.setBounds (getLocalBounds());
}

ReveriePanel::~ReveriePanel() { setLookAndFeel (nullptr); }

void ReveriePanel::nextFrame()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (now - lastFrame < 12.0) return; // environ 60 à 72 images par seconde, même sur un écran à 144 Hz
    if (isShowing()) screen.advance ((float) ((now - lastFrame) * 0.001));
    lastFrame = now;
}

juce::Point<float> ReveriePanel::noteCentre (int note) const
{
    return { firstX + columnWidth * (float) (note % kNotesPerRow),
             rowTop[note / kNotesPerRow] + (isBlackKey (noteMidi (scale, note)) ? blackY : whiteY) };
}

// Chaque potard garde son degré et ses réglages ; sa hauteur et sa couleur suivent le clavier.
void ReveriePanel::updateNotes()
{
    // Lu sur le paramètre lui-même : getRawParameterValue peut encore contenir l'ancienne valeur dans cette notification.
    const auto current = [this] (const char* id)
    {
        const auto* q = processor.state.getParameter (id);
        return juce::roundToInt (q->convertFrom0to1 (q->getValue()));
    };
    scale  = juce::jlimit (0, kNumScales - 1, current ("scale"));
    octave = juce::jlimit (kMinOctave, kMaxOctave, current ("octave"));
    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool black = isBlackKey (noteMidi (scale, n));
        const auto c = noteCentre (n);
        const juce::String name (noteName (scale, n, octave));
        knobs[2 * n]->setAppearance (black ? Knob::Style::black : Knob::Style::ivory, name, name);
        knobs[2 * n]->placeAt (c);
        knobs[2 * n + 1]->setAppearance (Knob::Style::micro, juce::String::fromUTF8 ("+\xc2\xbc"), name + " +50");
        knobs[2 * n + 1]->placeAt ({ c.x, rowTop[n / kNotesPerRow] + microY });
        levers[n]->setBounds (juce::Rectangle<int> (36, 100).withCentre ({ juce::roundToInt (c.x) + (black ? 47 : 52), juce::roundToInt (c.y) }));
        levers[n]->setTitle (name + " bend");
    }
    octaveValue.setText ((octave > 0 ? "+" : "") + juce::String (octave), juce::dontSendNotification);
    octaveDown.setEnabled (octave > kMinOctave);
    octaveUp.setEnabled (octave < kMaxOctave);
    backdrop.repaint();
}

void ReveriePanel::shiftOctave (int delta)
{
    octaveLink->setValueAsCompleteGesture ((float) juce::jlimit (kMinOctave, kMaxOctave, octave + delta));
}

void ReveriePanel::allOff()
{
    for (int i = 0; i < kNumSources; ++i)
    {
        auto* param = processor.state.getParameter (sourceId (i));
        param->beginChangeGesture();
        param->setValueNotifyingHost (0.0f); // le moteur lisse sur 10 ms
        param->endChangeGesture();
    }
}

void ReveriePanel::paintBackdrop (juce::Graphics& g) const
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (facade, getLocalBounds().toFloat());

    const float left = cheek + 22, right = (float) width - cheek - 22;
    const auto text = [&g] (const juce::String& t, float x, float y, float size, juce::Colour c, bool medium)
    {
        g.setColour (c); g.setFont (labelFont (size, medium));
        g.drawText (t, juce::Rectangle<float> (220, size + 6.0f).withCentre ({ x + 110.0f, y }), juce::Justification::centredLeft);
    };
    // sérigraphie : un titre et un filet par section
    const auto section = [&] (float y, const juce::String& title)
    {
        text (title, left, y, 13.0f, colours::text.withAlpha (0.8f), true);
        const float x = left + juce::GlyphArrangement::getStringWidth (labelFont (13.0f, true), title) + 12.0f;
        g.setColour (colours::text.withAlpha (0.20f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x, y - 0.4f, right, y + 0.4f));
    };
    section (rowTop[0] - 9, "Grave");
    section (rowTop[1] - 9, "Aigu");
    section (541, "Global");

    text ("Reverie", left, 57, 35.0f, colours::ivory, false);
    text ("Drone microtonal", left + 1, 86, 13.0f, colours::dim, false);
    text ("Son", 695, 20, 12.5f, colours::dim, false);
    text ("Gamme", 695, 74, 12.5f, colours::dim, false);
    g.setColour (colours::dim); g.setFont (labelFont (14.0f));
    g.drawText ("Octave", juce::Rectangle<float> (80, 18).withCentre ({ 688, globalY + 38 }), juce::Justification::centred);
}

ReverieEditor::ReverieEditor (ReverieProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    constexpr int w = ReveriePanel::width, h = ReveriePanel::height;
    setResizeLimits (w * 7 / 10, h * 7 / 10, w * 2, h * 2);
    getConstrainer()->setFixedAspectRatio ((double) w / h);

    // S'ouvre à une taille qui tient à l'écran, même avec une mise à l'échelle Windows de 150 %.
    double fit = 1.0;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        fit = juce::jlimit (0.7, 1.0, 0.82 * display->userArea.getHeight() / h);
    setSize (juce::roundToInt (w * fit), juce::roundToInt (h * fit));
}

void ReverieEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ReveriePanel::width));
}
