#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Potard à butées : le repère suit le bout de l'arc orange, de 0 à 100 %.
class Knob final : public juce::Component
{
public:
    enum class Style { ivory, black, small };

    Knob (juce::RangedAudioParameter& p, Style s)
        : parameter (p), style (s),
          attachment (p, [this] (float v) { value = parameter.convertTo0to1 (v); repaint(); })
    {
        attachment.sendInitialUpdate();
        setTitle (p.getName (32));
        setRepaintsOnMouseActivity (true);
    }

    // Texte affiché au centre à la place du volume (levier voisin survolé).
    void setReadout (const juce::String& text)
    {
        if (readout == text) return;
        readout = text;
        repaint();
    }

    void setAppearance (Style s, const juce::String& title)
    {
        style = s;
        setTitle (title);
        repaint();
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
                                : style == Style::black ? colours::black : juce::Colour (0xff2a2826);
        g.setGradientFill ({ base.brighter (0.25f), c.x - radius * 0.6f, body.getY(),
                             base.darker (0.35f), c.x + radius * 0.4f, body.getBottom(), false });
        g.fillEllipse (body);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawEllipse (body, 1.0f);
        const auto cap = body.reduced (radius * 0.2f);
        g.setGradientFill ({ base.darker (0.12f), c.x, cap.getY(), base.brighter (0.1f), c.x, cap.getBottom(), false });
        g.fillEllipse (cap);
        if (style == Style::small) // capuchon d'aluminium brossé
        {
            const auto metal = body.reduced (radius * 0.42f);
            g.setGradientFill ({ juce::Colour (0xffb9b5ac), metal.getX(), metal.getY(), juce::Colour (0xff5f5b54), metal.getRight(), metal.getBottom(), false });
            g.fillEllipse (metal);
        }

        // repère : même angle que le bout de l'arc
        const float angle = start + (end - start) * value;
        const juce::Point<float> dir (std::sin (angle), -std::cos (angle));
        g.setColour (style == Style::ivory ? colours::black : colours::ivory);
        g.drawLine ({ c + dir * (radius * (style == Style::small ? 0.62f : 0.55f)), c + dir * (radius * 0.95f) }, 2.5f);

        if (isMouseOverOrDragging() || readout.isNotEmpty())
        {
            auto text = readout.isNotEmpty() ? readout : parameter.getCurrentValueAsText();
            if (area.getWidth() < 54.0f) text = text.upToFirstOccurrenceOf (" dB", false, false);
            const auto box = juce::Rectangle<float> (juce::jmin (area.getWidth(), 70.0f), 17.0f).withCentre (c);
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
        attachment.setValueAsCompleteGesture (parameter.convertFrom0to1 (parameter.getDefaultValue()));
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float d = (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 0.04f : 0.2f);
        attachment.setValueAsCompleteGesture (parameter.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, value + d)));
    }

private:
    void turn (float delta)
    {
        attachment.setValueAsPartOfGesture (parameter.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, value + delta)));
    }

    juce::RangedAudioParameter& parameter;
    Style style;
    float value = 0, lastY = 0;
    juce::String readout;
    juce::ParameterAttachment attachment;
};
}
