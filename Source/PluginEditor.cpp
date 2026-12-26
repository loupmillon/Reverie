#include "PluginEditor.h"

using namespace reverie;

namespace
{
constexpr const char* globalIds[] { "master_gain", "space", "warmth", "brightness", "drift" };
constexpr const char* globalNames[] { "MASTER", "SPACE", "WARMTH", "BRIGHTNESS", "DRIFT" };
constexpr const char* menuFamilies[] { "ORIGINE", "KEYS", "LEAD", "|", "ANALOGIQUE", "PLANANT", "|", "ROND", "TRANCHANT", "TEXTURE", "CRÉATIF" }; // | : nouvelle colonne
constexpr float cheek = 30, lipHeight = 26;                         // joues et baguette en bois
constexpr float globalY = 592;
constexpr float rowTop[kNumRows] { 146, 350 };                      // haut de chaque rangée
constexpr float microY = 22, blackY = 102, whiteY = 138;            // centres, depuis le haut de la rangée
constexpr int microSize = 44, blackSize = 62, whiteSize = 76;
constexpr float firstX = cheek + 86, columnWidth = 117;             // même écart entre toutes les notes
constexpr int leverWidth = 26, leverHeight = 84;
float globalX (int i) { return cheek + 95.0f + (float) i * 108.0f; }
}

ReveriePanel::ReveriePanel (ReverieProcessor& p)
    : processor (p),
      cheekL (makeWood ((int) cheek * 2, height * 2, true, 3)), cheekR (makeWood ((int) cheek * 2, height * 2, true, 11)),
      lip (makeWood (width * 2, (int) lipHeight * 2, false, 7)),
      screen (p),
      frames (this, [this] { nextFrame(); })
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    addAndMakeVisible (backdrop);
    addAndMakeVisible (screen);
    screen.setBounds (246, 14, 424, 120);

    const auto add = [this] (const juce::String& id, Knob::Style style, float x, float y, int size)
    {
        auto* k = knobs.add (new Knob (*processor.state.getParameter (id), style));
        addAndMakeVisible (k);
        k->setBounds (juce::Rectangle<int> (size, size).withCentre ({ (int) x, (int) y }));
    };
    for (int i = 0; i < kNumSources; ++i)
        add (sourceId (i), Knob::Style::small, 0, 0, microSize);
    for (int i = 0; i < 5; ++i)
        add (globalIds[i], Knob::Style::small, globalX (i), globalY, 56);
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
            scaleRoot.addSectionHeader (kScales[(size_t) i].minor ? "MINEURES" : "MAJEURES");
        }
        scaleRoot.addItem (i + 1, juce::String::fromUTF8 (kScales[(size_t) i].name));
    }
    // SON : par famille ; l'identifiant reste le numéro du son, quel que soit l'ordre du menu
    auto& soundRoot = *soundBox.getRootMenu();
    for (const char* name : menuFamilies)
    {
        const auto family = juce::String::fromUTF8 (name);
        if (family == "|") { soundRoot.addColumnBreak(); continue; }
        soundRoot.addSectionHeader (family);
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
    addAndMakeVisible (soundBox); soundBox.setBounds (690, 32, 204, 30); soundBox.setTitle ("SON");
    addAndMakeVisible (scaleBox); scaleBox.setBounds (690, 92, 204, 30); scaleBox.setTitle ("GAMME");
    soundBox.setScrollWheelEnabled (true);
    soundLink = link ("sound", soundBox, nullptr);
    scaleLink = link ("scale", scaleBox, [this] { updateNotes(); });

    addAndMakeVisible (octaveDown); octaveDown.setBounds (634, (int) globalY - 17, 34, 34);
    addAndMakeVisible (octaveUp);   octaveUp.setBounds (706, (int) globalY - 17, 34, 34);
    addAndMakeVisible (octaveValue); octaveValue.setBounds (668, (int) globalY - 17, 38, 34);
    octaveValue.setJustificationType (juce::Justification::centred);
    octaveValue.setFont (technicalFont (17.0f, true));
    octaveValue.setColour (juce::Label::textColourId, colours::amber);
    octaveValue.setBorderSize ({});
    octaveDown.onClick = [this] { shiftOctave (-1); };
    octaveUp.onClick   = [this] { shiftOctave (1); };
    octaveLink = std::make_unique<juce::ParameterAttachment> (*processor.state.getParameter ("octave"), [this] (float) { updateNotes(); });

    addAndMakeVisible (allOffButton);
    allOffButton.setBounds (780, (int) globalY - 18, 96, 36);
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
        const auto place = [] (juce::Component& k, juce::Point<float> p, int size)
        {
            k.setBounds (juce::Rectangle<int> (size, size).withCentre (p.roundToInt()));
        };
        const int size = black ? blackSize : whiteSize;
        place (*knobs[2 * n], c, size);
        knobs[2 * n]->setAppearance (black ? Knob::Style::black : Knob::Style::ivory, name);
        place (*knobs[2 * n + 1], { c.x, rowTop[n / kNotesPerRow] + microY }, microSize);
        knobs[2 * n + 1]->setAppearance (Knob::Style::small, name + " +50");
        levers[n]->setBounds (juce::Rectangle<int> (leverWidth, leverHeight)
                                  .withCentre ({ juce::roundToInt (c.x) + size / 2 + 14, juce::roundToInt (c.y) }));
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
    const float w = (float) width, h = (float) height;
    const juce::Rectangle<float> face (cheek, 0, w - 2 * cheek, h - lipHeight);

    // façade noire et chaude, assombrie vers les bords
    g.setGradientFill ({ colours::panelLight, w * 0.5f, h * 0.25f, colours::panel, 0, h, true });
    g.fillRect (face);
    juce::Random random (50);
    for (int y = 0; y < (int) face.getBottom(); y += 2) // métal brossé, à peine visible
    {
        g.setColour (juce::Colours::white.withAlpha (0.012f * random.nextFloat()));
        g.fillRect (face.getX(), (float) y, face.getWidth(), 1.0f);
    }

    // bois : joues et baguette avant
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImage (lip, { 0, h - lipHeight, w, lipHeight });
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.10f), 0, h - lipHeight, juce::Colours::black.withAlpha (0.45f), 0, h, false });
    g.fillRect (0.0f, h - lipHeight, w, lipHeight);
    g.setColour (juce::Colours::black.withAlpha (0.75f)); g.fillRect (cheek, h - lipHeight - 1.5f, w - 2 * cheek, 2.0f);
    for (bool leftSide : { true, false })
    {
        const juce::Rectangle<float> r (leftSide ? 0.0f : w - cheek, 0, cheek, h);
        g.setOpacity (1.0f);
        g.drawImage (leftSide ? cheekL : cheekR, r);
        const float outside = leftSide ? r.getX() : r.getRight(), inside = leftSide ? r.getRight() : r.getX();
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.55f), outside, 0, juce::Colours::black.withAlpha (0.40f), inside, 0, false);
        shade.addColour (0.45, juce::Colours::white.withAlpha (0.07f)); // arête arrondie
        g.setGradientFill (shade); g.fillRect (r);
        g.setGradientFill ({ juce::Colours::black.withAlpha (0.55f), inside, 0, juce::Colours::transparentBlack, inside + (leftSide ? 14.0f : -14.0f), 0, false });
        g.fillRect (leftSide ? inside : inside - 14.0f, 0.0f, 14.0f, h - lipHeight);
    }

    const auto label = [&g] (const juce::String& t, float x, float y, float size, juce::Colour c)
    {
        g.setColour (c); g.setFont (labelFont (size, true));
        g.drawText (t, juce::Rectangle<float> (110, 18).withCentre ({ x, y }), juce::Justification::centred);
    };

    // sérigraphie : cadres et titres
    const auto section = [&] (juce::Rectangle<float> r, const juce::String& title)
    {
        g.setColour (colours::text.withAlpha (0.30f)); g.drawRoundedRectangle (r, 7.0f, 1.1f);
        g.setFont (labelFont (10.5f, true));
        const float tw = juce::GlyphArrangement::getStringWidth (labelFont (10.5f, true), title) + 14.0f;
        const juce::Rectangle<float> gap (r.getX() + 16.0f, r.getY() - 7.0f, tw, 14.0f);
        g.setColour (colours::panelLight.interpolatedWith (colours::panel, juce::jlimit (0.0f, 1.0f, std::abs (r.getY() - h * 0.25f) / h + 0.30f)));
        g.fillRect (gap);
        g.setColour (colours::text.withAlpha (0.85f)); g.drawText (title, gap, juce::Justification::centred);
    };
    section ({ cheek + 12, rowTop[0] - 3, w - 2 * cheek - 24, 197 }, "GRAVE");
    section ({ cheek + 12, rowTop[1] - 3, w - 2 * cheek - 24, 197 }, "AIGU");
    section ({ cheek + 12, 554, w - 2 * cheek - 24, 98 }, "GLOBAL");

    g.setColour (colours::ivory); g.setFont (labelFont (25.0f, true).withExtraKerningFactor (0.22f));
    g.drawText ("REVERIE", 48, 44, 196, 30, juce::Justification::centredLeft);
    g.setColour (colours::amber.withAlpha (0.8f)); g.fillRect (49.0f, 78.0f, 34.0f, 2.0f);
    g.setColour (colours::dim); g.setFont (labelFont (10.0f));
    g.drawText ("DRONE MICROTONAL", 48, 84, 190, 16, juce::Justification::centredLeft);
    g.setFont (labelFont (10.5f, true));
    g.drawText ("SON", 692, 15, 100, 15, juce::Justification::centredLeft);
    g.drawText ("GAMME", 692, 75, 100, 15, juce::Justification::centredLeft);

    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool black = isBlackKey (noteMidi (scale, n));
        const auto c = noteCentre (n);
        const float half = 0.5f * (float) (black ? blackSize : whiteSize);
        const float micro = rowTop[n / kNotesPerRow] + microY, top = micro + 37, bottom = c.y - half - 1;
        if (bottom > top)
        {
            g.setColour (colours::text.withAlpha (0.22f));
            g.drawLine (c.x, top, c.x, bottom, 1.1f);
        }
        label (juce::String::fromUTF8 ("+\xc2\xbc"), c.x, micro + 28, 11.0f, colours::dim);
        label (noteName (scale, n, octave), c.x, c.y + half + 8, 13.0f, colours::text);
    }
    for (int i = 0; i < 5; ++i) label (globalNames[i], globalX (i), globalY + 40, 10.5f, colours::dim);
    label ("OCTAVE", 687, globalY + 40, 10.5f, colours::dim);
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
