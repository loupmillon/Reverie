#pragma once
#include <JuceHeader.h>
#include "Assets.h"

namespace reverie
{
namespace colours
{
    const juce::Colour ivory { 0xffe8e2d0 }, ink { 0xff1b1815 }, amber { 0xffffab2e },
                       text { 0xffddd6c6 }, dim { 0xff9c9384 }, menu { 0xff161311 }, highlight { 0xff3d2f23 };
}

inline juce::Font labelFont (float height, bool medium = false)
{
    return juce::Font (juce::FontOptions (assets::typeface (medium)).withHeight (height)).withExtraKerningFactor (0.012f);
}

class CustomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, colours::text);
        setColour (juce::PopupMenu::backgroundColourId, colours::menu);
        setColour (juce::PopupMenu::textColourId, colours::text);
        setColour (juce::PopupMenu::headerTextColourId, colours::dim);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::highlight);
        setColour (juce::PopupMenu::highlightedTextColourId, colours::ivory);
    }

    // Le logement du menu fait partie de l'image de la façade : seuls le texte et le chevron sont dessinés.
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        juce::Path chevron;
        const float x = (float) w - 14.0f, y = (float) h * 0.5f - 1.5f;
        chevron.startNewSubPath (x - 4, y); chevron.lineTo (x, y + 4); chevron.lineTo (x + 4, y);
        g.setColour (box.isPopupActive() || box.isMouseOver (true) ? colours::amber : colours::dim);
        g.strokePath (chevron, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return labelFont (15.5f, true); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (5, 0, box.getWidth() - 28, box.getHeight());
        label.setFont (getComboBoxFont (box));
    }
    // Menu dessiné dans la fenêtre du plugin : il suit son échelle et ne passe pas derrière l'hôte.
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox& box, juce::Label& label) override
    {
        return LookAndFeel_V4::getOptionsForComboBoxPopupMenu (box, label).withParentComponent (box.getParentComponent());
    }
    juce::Font getPopupMenuFont() override { return labelFont (14.5f); }
    void getIdealPopupMenuItemSize (const juce::String& text, bool separator, int standard, int& w, int& h) override
    {
        LookAndFeel_V4::getIdealPopupMenuItemSize (text, separator, standard, w, h);
        h = 24;
    }
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        g.setFont (labelFont (12.5f, true));
        g.setColour (colours::amber.withAlpha (0.85f));
        g.drawText (name, area.reduced (12, 0).withTrimmedTop (3), juce::Justification::centredLeft);
    }
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool separator, bool active, bool over, bool ticked, bool subMenu,
                            const juce::String& text, const juce::String& shortcut, const juce::Drawable* icon, const juce::Colour* colour) override
    {
        if (separator || subMenu || icon != nullptr)
            return LookAndFeel_V4::drawPopupMenuItem (g, area, separator, active, over, ticked, subMenu, text, shortcut, icon, colour);
        if (over) { g.setColour (colours::highlight); g.fillRoundedRectangle (area.toFloat().reduced (3.0f, 1.0f), 3.0f); }
        if (ticked) { g.setColour (colours::amber); g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ (float) area.getX() + 13.0f, area.toFloat().getCentreY() })); }
        g.setColour (ticked || over ? colours::ivory : colours::text);
        g.setFont (labelFont (14.5f, ticked));
        g.drawText (text, area.withTrimmedLeft (22), juce::Justification::centredLeft);
    }
};
}
