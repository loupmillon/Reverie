#pragma once
#include <JuceHeader.h>

namespace reverie
{
namespace colours
{
    const juce::Colour panel { 0xff0d1614 }, panelLight { 0xff14211e }, trace { 0xff2a473e },
                       ivory { 0xffe8e2d0 }, black { 0xff17181a }, amber { 0xffffab2e },
                       text { 0xffcbc6b4 }, dim { 0xff77796e };
}

inline juce::Font technicalFont (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

class CustomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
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
        g.setFont (technicalFont (12.0f, true));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
};
}
