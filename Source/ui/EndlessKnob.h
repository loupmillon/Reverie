#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Encodeur sans butée : glissement relatif, valeur bornée, aucun rebouclage.
class EndlessKnob final : public juce::Component
{
public:
    enum class Style { ivory, black, small };

    EndlessKnob (juce::RangedAudioParameter& p, Style s)
        : parameter (p), style (s),
          attachment (p, [this] (float v) { valueChanged (parameter.convertTo0to1 (v)); })
    {
        attachment.sendInitialUpdate();
        setTitle (p.getName (32));
        setRepaintsOnMouseActivity (true);
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const auto c = area.getCentre();
        const float outer = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
        const float radius = outer - 6.0f;
        constexpr float start = -2.45f, end = 2.45f;

        juce::Path track, lit;
        track.addCentredArc (c.x, c.y, outer - 2.0f, outer - 2.0f, 0, start, end, true);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.strokePath (track, juce::PathStrokeType (2.5f));
        if (value > 0.0f)
        {
            lit.addCentredArc (c.x, c.y, outer - 2.0f, outer - 2.0f, 0, start, start + (end - start) * value, true);
            g.setColour (colours::amber.withAlpha (0.22f)); g.strokePath (lit, juce::PathStrokeType (6.0f));
            g.setColour (colours::amber);                   g.strokePath (lit, juce::PathStrokeType (2.5f));
        }

        const auto body = juce::Rectangle<float> (2 * radius, 2 * radius).withCentre (c);
        juce::Path disc; disc.addEllipse (body);
        juce::DropShadow (juce::Colours::black.withAlpha (0.65f), (int) (radius * 0.35f), { 0, (int) (radius * 0.18f) })
            .drawForPath (g, disc);

        const juce::Colour base = style == Style::ivory ? colours::ivory
                                : style == Style::black ? colours::black : juce::Colour (0xff34383a);
        g.setGradientFill ({ base.brighter (0.25f), c.x - radius * 0.6f, body.getY(),
                             base.darker (0.35f), c.x + radius * 0.4f, body.getBottom(), false });
        g.fillEllipse (body);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawEllipse (body, 1.0f);
        const auto cap = body.reduced (radius * 0.2f);
        g.setGradientFill ({ base.darker (0.12f), c.x, cap.getY(), base.brighter (0.1f), c.x, cap.getBottom(), false });
        g.fillEllipse (cap);

        // repère mécanique : tourne librement
        const juce::Point<float> dir (std::sin (angle), -std::cos (angle));
        g.setColour (style == Style::ivory ? colours::black : colours::ivory);
        g.drawLine ({ c + dir * (radius * 0.55f), c + dir * (radius * 0.9f) }, 2.5f);

        if (isMouseOverOrDragging())
        {
            const auto text = parameter.getCurrentValueAsText();
            const auto box = juce::Rectangle<float> (juce::jmin (area.getWidth(), 66.0f), 17.0f).withCentre (c);
            g.setColour (colours::black.withAlpha (0.92f)); g.fillRoundedRectangle (box, 3.0f);
            g.setColour (colours::amber); g.setFont (technicalFont (11.0f));
            g.drawText (text, box, juce::Justification::centred);
        }
    }

    bool hitTest (int x, int y) override
    {
        return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= getWidth() * 0.5f;
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        lastY = e.position.y;
        e.source.enableUnboundedMouseMovement (true);
        attachment.beginGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float delta = (lastY - e.position.y) / (e.mods.isShiftDown() ? 1500.0f : 220.0f);
        lastY = e.position.y;
        turn (delta);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        e.source.enableUnboundedMouseMovement (false);
        attachment.endGesture();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        attachment.setValueAsPartOfGesture (parameter.convertFrom0to1 (parameter.getDefaultValue()));
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float d = (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 0.04f : 0.2f);
        attachment.setValueAsCompleteGesture (parameter.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, value + d)));
    }

private:
    void turn (float delta)
    {
        const float target = juce::jlimit (0.0f, 1.0f, value + delta);
        angle += (delta - (target - value)) * 9.0f; // la rotation continue en butée de valeur
        attachment.setValueAsPartOfGesture (parameter.convertFrom0to1 (target));
        repaint();
    }
    void valueChanged (float normalised)
    {
        angle += (normalised - value) * 9.0f;
        value = normalised;
        repaint();
    }

    juce::RangedAudioParameter& parameter;
    Style style;
    float value = 0, angle = 0, lastY = 0;
    juce::ParameterAttachment attachment;
};
}
