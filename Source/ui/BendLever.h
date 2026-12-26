#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Levier de pitch bend façon sélecteur de micros de Stratocaster : plaque, fente, cinq crans, embout crème.
// Il reste où on le laisse. Les crans 0, ±100 et ±200 cents l'aimantent à 5 cents près ; Shift : réglage fin, sans aimant.
class BendLever final : public juce::Component
{
public:
    static constexpr float notch = 100.0f, pull = 5.0f; // écart entre les crans et portée de l'aimant, en cents

    static float magnetised (float cents)
    {
        const float nearest = notch * std::round (cents / notch);
        return std::abs (cents - nearest) <= pull ? nearest : cents;
    }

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
        if (dragging) attachment.endGesture(); // interface fermée pendant un geste
    }

    std::function<void (const juce::String&)> onReadout; // texte à afficher, vide quand la souris s'en va

    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        assets::draw (g, plate, c);

        // cinq crans gravés ; celui où le levier est posé s'allume
        for (int i = -2; i <= 2; ++i)
        {
            const float v = c.y - 0.5f * (float) i * travel;
            const bool here = std::abs (cents - notch * (float) i) < 0.05f;
            g.setColour (here && i != 0 ? colours::amber : colours::text.withAlpha (i == 0 ? 0.75f : 0.40f));
            for (float side : { -1.0f, 1.0f }) g.drawLine (c.x + side * 4.8f, v, c.x + side * 8.0f, v, 1.0f);
        }
        const float y = c.y - cents / limit * travel;
        if (std::abs (cents) > 0.05f)
        {
            const auto bar = juce::Rectangle<float>::leftTopRightBottom (c.x - 1.0f, juce::jmin (c.y, y), c.x + 1.0f, juce::jmax (c.y, y));
            g.setColour (colours::amber.withAlpha (0.22f)); g.fillRoundedRectangle (bar.expanded (1.5f, 0), 2.0f);
            g.setColour (colours::amber);                   g.fillRect (bar);
        }
        assets::draw (g, tip, { c.x, y + 3.0f }); // la tête, plus haute que la plaque, est vue décalée vers le haut
    }

    bool hitTest (int x, int y) override { return getLocalBounds().reduced (6, 7).contains (x, y); }

    void mouseEnter (const juce::MouseEvent&) override { report(); }
    void mouseExit  (const juce::MouseEvent&) override { report(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        lastY = e.position.y; raw = cents;
        dragging = true;
        e.source.enableUnboundedMouseMovement (true);
        attachment.beginGesture();
        report();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const bool fine = e.mods.isShiftDown();
        raw = juce::jlimit (-limit, limit, raw + (lastY - e.position.y) * (fine ? 0.25f : 2.0f));
        lastY = e.position.y;
        attachment.setValueAsPartOfGesture (fine ? raw : magnetised (raw));
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        e.source.enableUnboundedMouseMovement (false);
        dragging = false;
        attachment.endGesture();
        report();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { attachment.setValueAsCompleteGesture (0.0f); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float d = (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 8.0f : 80.0f);
        const float next = juce::jlimit (-limit, limit, cents + d);
        attachment.setValueAsCompleteGesture (e.mods.isShiftDown() ? next : magnetised (next));
    }

private:
    static constexpr float travel = 23.0f; // course du centre à une extrémité
    void report()
    {
        if (onReadout) onReadout (isMouseOverOrDragging() ? parameter.getCurrentValueAsText() : juce::String());
    }

    juce::RangedAudioParameter& parameter;
    const float limit;
    const juce::Image plate = assets::image ("lever_png"), tip = assets::image ("tip_png");
    float cents = 0, raw = 0, lastY = 0;
    bool dragging = false;
    juce::ParameterAttachment attachment;
};
}
