#include "PluginEditor.h"

using namespace reverie;

namespace
{
constexpr float noteX[kNumNotes] { 95, 207, 319, 431, 543, 618, 693, 805 };
constexpr const char* globalIds[] { "master_gain", "space", "warmth", "brightness", "drift" };
constexpr const char* globalNames[] { "MASTER", "SPACE", "WARMTH", "BRIGHTNESS", "DRIFT" };
constexpr float microY = 130, accidentalY = 260, naturalY = 350, globalY = 512;
float globalX (int i) { return 95.0f + (float) i * 112.0f; }
}

ReveriePanel::ReveriePanel (ReverieProcessor& p) : processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);

    const auto add = [this] (const juce::String& id, EndlessKnob::Style style, float x, float y, int size)
    {
        auto* k = knobs.add (new EndlessKnob (*processor.state.getParameter (id), style));
        addAndMakeVisible (k);
        k->setBounds (juce::Rectangle<int> (size, size).withCentre ({ (int) x, (int) y }));
    };

    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool acc = kNotes[(size_t) n].accidental;
        add (sourceId (2 * n), acc ? EndlessKnob::Style::black : EndlessKnob::Style::ivory,
             noteX[n], acc ? accidentalY : naturalY, acc ? 86 : 100);
        add (sourceId (2 * n + 1), EndlessKnob::Style::small, noteX[n], microY, 66);
    }
    for (int i = 0; i < 5; ++i)
        add (globalIds[i], EndlessKnob::Style::small, globalX (i), globalY, 56);

    addAndMakeVisible (allOffButton);
    allOffButton.setBounds (750, 494, 96, 36);
    allOffButton.onClick = [this] { allOff(); };
    setSize (width, height);
}

ReveriePanel::~ReveriePanel() { setLookAndFeel (nullptr); }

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
    g.drawText ("D MIN", 732, 30, 120, 20, juce::Justification::centredRight);

    const auto label = [&g] (const juce::String& t, float x, float y, float size, juce::Colour c)
    {
        g.setColour (c); g.setFont (technicalFont (size, true));
        g.drawText (t, juce::Rectangle<float> (90, 16).withCentre ({ x, y }), juce::Justification::centred);
    };

    for (int n = 0; n < kNumNotes; ++n)
    {
        const bool acc = kNotes[(size_t) n].accidental;
        const float x = noteX[n], top = microY + 46, bottom = (acc ? accidentalY - 46 : naturalY - 54);
        g.setColour (colours::trace);
        g.drawLine (x, top, x, bottom, 1.5f);
        g.fillEllipse (x - 3, top - 3, 6, 6); g.fillEllipse (x - 3, bottom - 3, 6, 6);
        label (juce::String::fromUTF8 ("+\xc2\xbc"), x, microY + 38, 11.0f, colours::dim);
        label (kNotes[(size_t) n].name, x, acc ? accidentalY + 53 : naturalY + 66, 14.0f, colours::text);
    }

    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (40, 456, 820, 108, 8.0f);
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
