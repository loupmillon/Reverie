#pragma once
#include <JuceHeader.h>

namespace reverie
{
// Noyer sombre dessiné par calcul : veines étirées dans le sens du fil, sans image embarquée.
inline juce::Image makeWood (int width, int height, bool grainIsVertical, int seed)
{
    juce::Image image (juce::Image::RGB, width, height, true);
    juce::Image::BitmapData pixels (image, juce::Image::BitmapData::writeOnly);

    const auto hash = [seed] (int x, int y)
    {
        auto h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + (juce::uint32) seed * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    };
    const auto noise = [&hash] (float x, float y)
    {
        const int ix = (int) std::floor (x), iy = (int) std::floor (y);
        float fx = x - (float) ix, fy = y - (float) iy;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        const float a = hash (ix, iy) + fx * (hash (ix + 1, iy) - hash (ix, iy));
        const float b = hash (ix, iy + 1) + fx * (hash (ix + 1, iy + 1) - hash (ix, iy + 1));
        return a + fy * (b - a);
    };

    const juce::Colour dark (0xff24130b), mid (0xff4a2a18), light (0xff784a2b);
    for (int py = 0; py < height; ++py)
        for (int px = 0; px < width; ++px)
        {
            const float across = (float) (grainIsVertical ? px : py) * 0.5f, along = (float) (grainIsVertical ? py : px) * 0.5f;
            const float warp = 7.0f * noise (across * 0.05f, along * 0.008f) + 2.0f * noise (across * 0.2f, along * 0.03f);
            const float rings = 0.5f + 0.5f * std::sin ((across + warp * 2.2f) * 0.62f);
            const float fibre = noise (across * 1.7f, along * 0.045f), pore = noise (across * 3.1f, along * 0.12f);
            float v = 0.18f + 0.42f * rings * rings + 0.38f * fibre;
            if (pore > 0.80f) v -= (pore - 0.80f) * 2.4f;
            v = juce::jlimit (0.0f, 1.0f, v);
            pixels.setPixelColour (px, py, v < 0.5f ? dark.interpolatedWith (mid, v * 2.0f) : mid.interpolatedWith (light, v * 2.0f - 1.0f));
        }
    return image;
}
}
