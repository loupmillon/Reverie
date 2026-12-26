#pragma once
#include <JuceHeader.h>

// Images rendues en 3D par Tools/render, à deux pixels par point d'interface.
namespace reverie::assets
{
inline juce::Image image (const char* resource)
{
    int size = 0;
    const char* data = BinaryData::getNamedResource (resource, size);
    jassert (data != nullptr);
    return juce::ImageCache::getFromMemory (data, size);
}

inline void draw (juce::Graphics& g, const juce::Image& sprite, juce::Point<float> centre)
{
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (sprite, juce::Rectangle<float> ((float) sprite.getWidth() * 0.5f, (float) sprite.getHeight() * 0.5f).withCentre (centre));
}

inline juce::Typeface::Ptr typeface (bool medium)
{
    static const juce::Typeface::Ptr regular = juce::Typeface::createSystemTypefaceFor (BinaryData::HankenGrotesk400_ttf, BinaryData::HankenGrotesk400_ttfSize);
    static const juce::Typeface::Ptr strong  = juce::Typeface::createSystemTypefaceFor (BinaryData::HankenGrotesk500_ttf, BinaryData::HankenGrotesk500_ttfSize);
    return medium ? strong : regular;
}
}
