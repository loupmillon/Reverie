#pragma once
#include <JuceHeader.h>
#include "CustomLookAndFeel.h"

namespace reverie
{
// Touche moulée dans son logement noir : elle bascule quand on appuie.
class RockerButton final : public juce::Button
{
public:
    RockerButton (const juce::String& name, const char* upImage, const char* downImage, juce::Colour ink)
        : juce::Button (name), up (assets::image (upImage)), down (assets::image (downImage)), print (ink) {}

    // Le composant déborde de la touche pour laisser la place à son ombre.
    void placeAt (juce::Point<int> centre) { setBounds (juce::Rectangle<int> (up.getWidth() / 2, up.getHeight() / 2).withCentre (centre)); }
    bool hitTest (int x, int y) override { return getLocalBounds().reduced (14).contains (x, y); }

    void paintButton (juce::Graphics& g, bool over, bool pressed) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        assets::draw (g, pressed ? down : up, c);
        g.setFont (labelFont (14.0f, true));
        g.setColour (print.withAlpha (! isEnabled() ? 0.30f : over ? 1.0f : 0.88f));
        g.drawText (getButtonText(), juce::Rectangle<float> ((float) getWidth(), 18.0f).withCentre ({ c.x, c.y + (pressed ? 10.5f : 9.5f) }), juce::Justification::centred);
    }

private:
    const juce::Image up, down;
    const juce::Colour print;
};
}
