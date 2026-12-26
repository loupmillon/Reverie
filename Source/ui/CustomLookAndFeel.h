#pragma once
#include <JuceHeader.h>

namespace reverie
{
namespace colours
{
    const juce::Colour panel { 0xff100f0e }, panelLight { 0xff1d1b19 }, trace { 0xff5b4632 },
                       ivory { 0xffe8e2d0 }, black { 0xff17181a }, amber { 0xffffab2e },
                       text { 0xffd8d0bd }, dim { 0xff968d7c };
}

inline juce::Font technicalFont (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font labelFont (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain)).withExtraKerningFactor (0.05f);
}

class CustomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, colours::text);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff15110e));
        setColour (juce::PopupMenu::textColourId, colours::text);
        setColour (juce::PopupMenu::headerTextColourId, colours::amber);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::trace);
        setColour (juce::PopupMenu::highlightedTextColourId, colours::ivory);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, down ? 1.0f : 2.0f), 5.0f);
        g.setGradientFill ({ juce::Colour (0xff2b2d2d), r.getX(), r.getY(), colours::black, r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (down ? colours::amber : colours::dim.withAlpha (over ? 0.9f : 0.5f));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down) override
    {
        g.setColour (down ? colours::amber : colours::text);
        g.setFont (labelFont (12.0f, true));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> ((float) w, (float) h).reduced (1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, 4.0f);
        g.setColour (down || box.isPopupActive() ? colours::amber : colours::dim.withAlpha (box.isMouseOver (true) ? 0.9f : 0.5f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        juce::Path arrow;
        const float x = (float) w - 15.0f, y = (float) h * 0.5f;
        arrow.addTriangle (x - 4, y - 2, x + 4, y - 2, x, y + 3);
        g.setColour (colours::amber); g.fillPath (arrow);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return labelFont (14.0f, true); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
    // Menu dessiné dans la fenêtre du plugin : il suit son échelle et ne passe pas derrière l'hôte.
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox& box, juce::Label& label) override
    {
        return LookAndFeel_V4::getOptionsForComboBoxPopupMenu (box, label).withParentComponent (box.getParentComponent());
    }
    juce::Font getPopupMenuFont() override { return labelFont (14.0f); }
};
}
