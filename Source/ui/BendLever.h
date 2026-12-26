#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Levier de pitch bend façon sélecteur de micros de Stratocaster : plaque, fente, cinq crans, embout crème.
// Il revient seul au centre quand on le lâche.
class BendLever final : public juce::Component
{
public:
    static constexpr bool springsBack = true; // false : le levier reste où on le laisse

    explicit BendLever (juce::RangedAudioParameter& p)
        : parameter (p),
          limit (p.getNormalisableRange().end),
          attachment (p, [this] (float v) { cents = v; repaint(); report(); })
    {
        attachment.sendInitialUpdate();
        setRepaintsOnMouseActivity (true);
    }

    ~BendLever() override
    {
        if (dragging) release(); // interface fermée pendant un geste
    }

    std::function<void (const juce::String&)> onReadout; // texte à afficher, vide quand la souris s'en va

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const float cx = area.getCentreX(), cy = area.getCentreY(), y = cy - cents / limit * travel();

        // plaque et ses deux vis
        const auto plate = area.reduced (3.0f, 0.5f);
        g.setGradientFill ({ juce::Colour (0xff3a403f), cx, plate.getY(), juce::Colour (0xff1c2020), cx, plate.getBottom(), false });
        g.fillRoundedRectangle (plate, 4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (plate, 4.0f, 1.0f);
        for (float v : { plate.getY() + 5.0f, plate.getBottom() - 5.0f })
        {
            g.setColour (juce::Colour (0xff9a9f98)); g.fillEllipse (cx - 2.5f, v - 2.5f, 5, 5);
            g.setColour (colours::black);            g.drawLine (cx - 1.5f, v - 1.0f, cx + 1.5f, v + 1.0f, 0.9f);
        }

        // cinq crans, puis la fente
        for (int i = -2; i <= 2; ++i)
        {
            const float v = cy - 0.5f * (float) i * travel();
            g.setColour (i == 0 ? colours::amber : colours::dim);
            g.drawLine (plate.getX() + 1.5f, v, plate.getX() + 4.5f, v, 1.0f);
            g.drawLine (plate.getRight() - 4.5f, v, plate.getRight() - 1.5f, v, 1.0f);
        }
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (juce::Rectangle<float> (4.0f, 2 * travel() + 6.0f).withCentre ({ cx, cy }), 2.0f);
        if (std::abs (cents) > 0.05f)
        {
            g.setColour (colours::amber);
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (cx - 1.5f, juce::jmin (cy, y), cx + 1.5f, juce::jmax (cy, y)));
        }

        // embout
        const auto tip = juce::Rectangle<float> (14.0f, 11.0f).withCentre ({ cx, y });
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (tip.translated (0, 2.0f).expanded (0.5f), 4.0f);
        const auto cream = isMouseOverOrDragging() ? colours::ivory.brighter (0.4f) : colours::ivory;
        g.setGradientFill ({ cream, cx, tip.getY(), cream.darker (0.45f), cx, tip.getBottom(), false });
        g.fillRoundedRectangle (tip, 4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine (cx - 4, y, cx + 4, y, 1.0f);
        g.drawRoundedRectangle (tip, 4.0f, 0.8f);
    }

    void mouseEnter (const juce::MouseEvent&) override { report(); }
    void mouseExit  (const juce::MouseEvent&) override { report(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        lastY = e.position.y; raw = cents;
        dragging = true;
        attachment.beginGesture();
        report();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        raw += (lastY - e.position.y) * limit / travel() * (e.mods.isShiftDown() ? 0.1f : 1.0f);
        lastY = e.position.y;
        attachment.setValueAsPartOfGesture (juce::jlimit (-limit, limit, raw)); // raw non borné : l'embout reste sous la souris
    }
    void mouseUp (const juce::MouseEvent&) override { release(); report(); }

private:
    float travel() const { return (float) getHeight() * 0.5f - 17.0f; } // course du centre à une extrémité
    void release()
    {
        dragging = false;
        if (springsBack) attachment.setValueAsPartOfGesture (0.0f); // le moteur lisse le retour
        attachment.endGesture();
    }
    void report()
    {
        if (onReadout) onReadout (isMouseOverOrDragging() ? parameter.getCurrentValueAsText() : juce::String());
    }

    juce::RangedAudioParameter& parameter;
    const float limit;
    float cents = 0, raw = 0, lastY = 0;
    bool dragging = false;
    juce::ParameterAttachment attachment;
};
}
