#include "PluginEditor.h"

using namespace reverie;

namespace
{
constexpr const char* globalIds[] { "master_gain", "space", "warmth", "brightness", "drift" };
constexpr const char* globalNames[] { "MASTER", "SPACE", "WARMTH", "BRIGHTNESS", "DRIFT" };
constexpr float globalY = 522;
constexpr float rowTop[kNumRows] { 72, 276 };                       // haut de chaque rangée
constexpr float microY = 22, blackY = 102, whiteY = 138;            // centres, depuis le haut de la rangée
constexpr int microSize = 44, blackSize = 62, whiteSize = 76;
constexpr float firstX = 86, columnWidth = 117;                     // même écart entre toutes les notes
constexpr int leverWidth = 26, leverHeight = 84;
float globalX (int i) { return 95.0f + (float) i * 112.0f; }
}

ReveriePanel::ReveriePanel (ReverieProcessor& p) : processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);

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
    // SON : groupé par famille
    auto& soundRoot = *soundBox.getRootMenu();
    for (int i = 0; i < kNumSounds; ++i)
    {
        const auto family = juce::String::fromUTF8 (kSounds[(size_t) i].family);
        if (i == 0 || family != juce::String::fromUTF8 (kSounds[(size_t) i - 1].family)) soundRoot.addSectionHeader (family);
        soundRoot.addItem (i + 1, juce::String::fromUTF8 (kSounds[(size_t) i].name));
    }
    addAndMakeVisible (soundBox); soundBox.setBounds (392, 26, 180, 28); soundBox.setTitle ("SON");
    addAndMakeVisible (scaleBox); scaleBox.setBounds (662, 26, 190, 28); scaleBox.setTitle ("GAMME");
    auto& scaleParameter = *processor.state.getParameter ("scale");
    soundMenu = std::make_unique<juce::ComboBoxParameterAttachment> (*processor.state.getParameter ("sound"), soundBox);
    scaleMenu = std::make_unique<juce::ComboBoxParameterAttachment> (scaleParameter, scaleBox);
    scaleListener = std::make_unique<juce::ParameterAttachment> (scaleParameter, [this] (float v) { applyScale (juce::roundToInt (v)); });
    scaleListener->sendInitialUpdate();

    addAndMakeVisible (allOffButton);
    allOffButton.setBounds (750, 504, 96, 36);
    allOffButton.onClick = [this] { allOff(); };
    setSize (width, height);
}

ReveriePanel::~ReveriePanel() { setLookAndFeel (nullptr); }

juce::Point<float> ReveriePanel::noteCentre (int note) const
{
    return { firstX + columnWidth * (float) (note % kNotesPerRow),
             rowTop[note / kNotesPerRow] + (isBlackKey (noteMidi (scale, note)) ? blackY : whiteY) };
}

// Chaque potard garde son degré et ses réglages ; sa hauteur et sa couleur suivent le clavier.
void ReveriePanel::applyScale (int newScale)
{
    scale = juce::jlimit (0, kNumScales - 1, newScale);
    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool black = isBlackKey (noteMidi (scale, n));
        const auto c = noteCentre (n);
        const juce::String name (noteName (scale, n));
        const auto place = [] (juce::Component& k, juce::Point<float> p, int size)
        {
            k.setBounds (juce::Rectangle<int> (size, size).withCentre (p.roundToInt()));
        };
        place (*knobs[2 * n], c, black ? blackSize : whiteSize);
        knobs[2 * n]->setAppearance (black ? Knob::Style::black : Knob::Style::ivory, name);
        place (*knobs[2 * n + 1], { c.x, rowTop[n / kNotesPerRow] + microY }, microSize);
        knobs[2 * n + 1]->setAppearance (Knob::Style::small, name + " +50");
        const int size = black ? blackSize : whiteSize;
        levers[n]->setBounds (juce::Rectangle<int> (leverWidth, leverHeight)
                                  .withCentre ({ juce::roundToInt (c.x) + size / 2 + 14, juce::roundToInt (c.y) }));
        levers[n]->setTitle (name + " bend");
    }
    repaint();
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

void ReveriePanel::paint (juce::Graphics& g)
{
    g.fillAll (colours::black);
    const auto board = getLocalBounds().toFloat().reduced (8.0f);
    g.setGradientFill ({ colours::panelLight, 450, 0, colours::panel, 450, 600, false });
    g.fillRoundedRectangle (board, 10.0f);

    // pistes de circuit imprimé (dessin déterministe)
    juce::Random random (50);
    g.setColour (colours::trace.withAlpha (0.28f));
    for (int i = 0; i < 70; ++i)
    {
        juce::Point<float> a (20.0f + random.nextFloat() * 800.0f, 20.0f + random.nextFloat() * 530.0f);
        const float run = 20.0f + random.nextFloat() * 70.0f;
        const float diag = (random.nextBool() ? 1.0f : -1.0f) * (8.0f + random.nextFloat() * 18.0f);
        juce::Path t;
        t.startNewSubPath (a);
        t.lineTo (a.x + run * 0.5f, a.y);
        t.lineTo (a.x + run * 0.5f + std::abs (diag), a.y + diag);
        t.lineTo (a.x + run + std::abs (diag), a.y + diag);
        g.strokePath (t, juce::PathStrokeType (1.2f));
        g.drawEllipse (a.x - 2.5f, a.y - 2.5f, 5.0f, 5.0f, 1.2f);
        g.fillEllipse (t.getCurrentPosition().x - 2.0f, t.getCurrentPosition().y - 2.0f, 4.0f, 4.0f);
    }

    for (float x : { 24.0f, 876.0f })
        for (float y : { 24.0f, 576.0f })
        {
            g.setColour (juce::Colour (0xff5d625c)); g.fillEllipse (x - 6, y - 6, 12, 12);
            g.setColour (colours::black); g.drawLine (x - 4, y - 3, x + 4, y + 3, 1.6f);
        }

    g.setColour (colours::text); g.setFont (technicalFont (19.0f, true));
    g.drawText ("R E V E R I E", 48, 28, 240, 24, juce::Justification::centredLeft);
    g.setColour (colours::dim); g.setFont (technicalFont (11.0f));
    g.drawText ("SON", 332, 30, 52, 20, juce::Justification::centredRight);
    g.drawText ("GAMME", 594, 30, 60, 20, juce::Justification::centredRight);

    const auto label = [&g] (const juce::String& t, float x, float y, float size, juce::Colour c)
    {
        g.setColour (c); g.setFont (technicalFont (size, true));
        g.drawText (t, juce::Rectangle<float> (90, 16).withCentre ({ x, y }), juce::Justification::centred);
    };

    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool black = isBlackKey (noteMidi (scale, n));
        const auto c = noteCentre (n);
        const float half = 0.5f * (float) (black ? blackSize : whiteSize);
        const float micro = rowTop[n / kNotesPerRow] + microY, top = micro + 37, bottom = c.y - half - 1;
        if (bottom > top)
        {
            g.setColour (colours::trace);
            g.drawLine (c.x, top, c.x, bottom, 1.5f);
            g.fillEllipse (c.x - 2.5f, bottom - 2.5f, 5, 5);
        }
        label (juce::String::fromUTF8 ("+\xc2\xbc"), c.x, micro + 28, 11.0f, colours::dim);
        label (noteName (scale, n), c.x, c.y + half + 9, black ? 12.0f : 13.0f, colours::text);
    }

    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (40, 480, 820, 96, 8.0f);
    for (int i = 0; i < 5; ++i) label (globalNames[i], globalX (i), globalY + 39, 10.0f, colours::dim);
}

ReverieEditor::ReverieEditor (ReverieProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (675, 450, 1350, 900);
    getConstrainer()->setFixedAspectRatio (1.5);
    setSize (ReveriePanel::width, ReveriePanel::height);
}

void ReverieEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ReveriePanel::width));
}
