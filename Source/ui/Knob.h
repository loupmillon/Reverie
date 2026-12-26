#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Potard à butées, rendu en 3D. Le corps cannelé tourne par images ; le repère est tracé par-dessus, sur le dessus
// du capuchon, au même angle que le bout de l'arc orange (0 à 100 %).
class Knob final : public juce::Component
{
public:
    enum class Style { ivory, black, global, micro };

    Knob (juce::RangedAudioParameter& p, Style s, const juce::String& text)
        : parameter (p), label (text),
          attachment (p, [this] (float v) { value = parameter.convertTo0to1 (v); repaint(); })
    {
        setAppearance (s, text, p.getName (32));
        attachment.sendInitialUpdate();
        setRepaintsOnMouseActivity (true);
    }

    // Texte affiché à la place du nom (levier voisin survolé).
    void setReadout (const juce::String& text)
    {
        if (readout == text) return;
        readout = text;
        repaint();
    }

    void setAppearance (Style s, const juce::String& text, const juce::String& title)
    {
        style = s; look = &looks()[(size_t) s];
        strip = assets::image (look->resource);
        label = text;
        setTitle (title);
        repaint();
    }

    void placeAt (juce::Point<float> centre) { setBounds (juce::Rectangle<int> (look->size, look->size).withCentre (centre.roundToInt())); }

    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float angle = start + (end - start) * value;

        // le motif des cannelures se répète : quelques images suffisent pour tout le tour
        const float period = juce::MathConstants<float>::twoPi / (float) look->flutes;
        const float turn = (angle - start) / period;
        const int frame = juce::roundToInt ((turn - std::floor (turn)) * (float) look->frames) % look->frames;
        const int side = strip.getHeight();
        assets::draw (g, strip.getClippedImage ({ frame * side, 0, side, side }), c);

        // arc lumineux
        juce::Path track, lit;
        track.addCentredArc (c.x, c.y, look->arc, look->arc, 0, start, end, true);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.strokePath (track, juce::PathStrokeType (2.6f));
        g.setColour (juce::Colours::white.withAlpha (0.05f)); g.strokePath (track, juce::PathStrokeType (1.0f));
        if (value > 0.0f)
        {
            lit.addCentredArc (c.x, c.y, look->arc, look->arc, 0, start, angle, true);
            g.setColour (colours::amber.withAlpha (0.10f)); g.strokePath (lit, juce::PathStrokeType (8.0f));
            g.setColour (colours::amber.withAlpha (0.20f)); g.strokePath (lit, juce::PathStrokeType (4.6f));
            g.setColour (colours::amber);                   g.strokePath (lit, juce::PathStrokeType (1.9f));
        }

        // repère, projeté sur le dessus du capuchon vu légèrement de face
        const juce::Point<float> top (c.x, c.y - look->height * tiltSine), dir (std::sin (angle), -std::cos (angle) * tiltCosine);
        const juce::Line<float> mark (top + dir * look->markFrom, top + dir * look->markTo);
        const auto stroke = [&g] (juce::Line<float> l, float width, juce::Colour colour)
        {
            juce::Path p; p.startNewSubPath (l.getStart()); p.lineTo (l.getEnd());
            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        };
        if (style == Style::micro) // trait lumineux : il s'allume avec la note
        {
            const float light = value > 0.0f ? 0.55f + 0.45f * value : 0.0f;
            stroke (mark, 6.0f, colours::amber.withAlpha (0.16f * light));
            stroke (mark, 3.6f, colours::amber.withAlpha (0.25f * light));
            stroke (mark, 1.8f, colours::dim.interpolatedWith (colours::amber.brighter (0.25f), light));
        }
        else
        {
            const bool dark = style != Style::black;
            stroke (mark, 2.9f, (dark ? juce::Colours::white : juce::Colours::black).withAlpha (0.30f)); // bord gravé
            stroke (mark, 2.0f, dark ? colours::ink : colours::ivory);
        }

        // nom sous le potard, remplacé par la valeur au survol
        const bool showsValue = isMouseOverOrDragging() || readout.isNotEmpty();
        g.setFont (labelFont (look->fontHeight, style == Style::ivory || style == Style::black));
        g.setColour (showsValue ? colours::amber : style == Style::micro || style == Style::global ? colours::dim : colours::text);
        g.drawText (readout.isNotEmpty() ? readout : showsValue ? parameter.getCurrentValueAsText() : label,
                    juce::Rectangle<float> ((float) getWidth(), 18.0f).withCentre ({ c.x, c.y + look->labelY }), juce::Justification::centred);
    }

    bool hitTest (int x, int y) override
    {
        return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= look->arc + 2.0f;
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

    // Dimensions des modèles 3D (Tools/render/knobs.py), en points d'interface.
    struct Look { const char* resource; int size, frames, flutes; float arc, height, markFrom, markTo, labelY, fontHeight; };
    static const std::array<Look, 4>& looks()
    {
        static const std::array<Look, 4> all {{ { "ivory_png",  110, 12, 20, 34.5f, 18.6f, 5.5f, 17.4f, 46.0f, 15.0f },
                                                { "black_png",   96, 12, 20, 29.5f, 15.5f, 4.5f, 14.4f, 40.5f, 15.0f },
                                                { "global_png",  88, 12, 20, 27.0f, 15.0f, 3.5f, 12.9f, 38.0f, 14.0f },
                                                { "micro_png",   66,  5, 36, 20.5f, 17.8f, 3.2f,  9.8f, 27.0f, 12.5f } }};
        return all;
    }
    static constexpr float start = -2.45f, end = 2.45f, tiltSine = 0.2588f, tiltCosine = 0.9659f;

    juce::RangedAudioParameter& parameter;
    Style style = Style::ivory;
    const Look* look = nullptr;
    juce::Image strip;
    float value = 0, lastY = 0;
    juce::String label, readout;
    juce::ParameterAttachment attachment;
};
}
