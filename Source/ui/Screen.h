#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "CustomLookAndFeel.h"

namespace reverie
{
// Écran noir : forme d'onde fluide au centre, et une animation blanche pour chaque réglage touché.
// Il observe les paramètres lui-même : souris, automation et contrôleur déclenchent les mêmes effets.
class Screen final : public juce::Component
{
public:
    explicit Screen (ReverieProcessor& p) : processor (p), sounds (makeSounds())
    {
        setInterceptsMouseClicks (false, false);
        const auto& all = processor.getParameters();
        for (auto* q : all) seen.push_back (q->getValue());
        const auto index = [&] (const juce::String& id) { return processor.state.getParameter (id)->getParameterIndex(); };
        roles.resize ((size_t) all.size());
        for (int i = 0; i < kNumSources; ++i) roles[(size_t) index (sourceId (i))] = { Focus::note, i };
        for (int n = 0; n < kNumNotes; ++n)   roles[(size_t) index (bendId (n))] = { Focus::bend, n };
        roles[(size_t) index ("master_gain")] = { Focus::master, 0 };
        roles[(size_t) index ("space")]       = { Focus::space, 0 };
        roles[(size_t) index ("warmth")]      = { Focus::warmth, 0 };
        roles[(size_t) index ("brightness")]  = { Focus::brightness, 0 };
        roles[(size_t) index ("drift")]       = { Focus::drift, 0 };
        roles[(size_t) index ("scale")]       = { Focus::scale, 0 };
        roles[(size_t) index ("sound")]       = { Focus::sound, 0 };
        roles[(size_t) index ("octave")]      = { Focus::octave, 0 };
        focus = Focus::sound; energy = 1.0f;
        zoom.x = zoomTarget();
    }

    void allOff() { focus = Focus::allOff; energy = 1.0f; for (int i = 0; i < 3; ++i) ring (0.5f, 0.5f, 26.0f - 9.0f * (float) i, 70, 0.8f); }

    // Avance l'animation ; appelé à chaque image, dt en secondes.
    void advance (float dt)
    {
        dt = juce::jlimit (0.001f, 0.05f, dt);
        clock += dt;
        energy = juce::jmax (0.0f, energy - dt / 1.6f);
        watchParameters();
        for (int n = 0; n < kNumNotes; ++n) bends[(size_t) n].step (value (bendId (n)) / (float) kBendCents, 420.0f, 11.0f, dt);
        zoom.step (zoomTarget(), 160.0f, 12.0f, dt);
        thickness.step (energyOf (Focus::warmth) * value ("warmth"), 120.0f, 16.0f, dt);
        spread.step (energyOf (Focus::drift) * value ("drift"), 90.0f, 14.0f, dt);
        followWave (dt);
        emitParticles (dt);
        for (auto& q : particles) { q.age += dt; q.x += q.vx * dt; q.y += q.vy * dt; q.r += q.vr * dt; }
        particles.erase (std::remove_if (particles.begin(), particles.end(), [] (const Particle& q) { return q.age >= q.life; }), particles.end());
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        // le cadre et son renfoncement font partie de l'image de la façade
        const auto glass = getLocalBounds().toFloat();
        constexpr float corner = 10.0f;
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (glass, corner);

        {
            juce::Graphics::ScopedSaveState saved (g);
            juce::Path clip; clip.addRoundedRectangle (glass, corner);
            g.reduceClipRegion (clip);
            area = glass;
            drawParticles (g);
            drawFocusBehind (g);
            drawWave (g);
            drawFocusFront (g);
            drawText (g);

            // verre : reflet doux d'une fenêtre en haut à gauche, liseré clair sur le bord bas, ombre du cadre en haut
            g.setGradientFill ({ juce::Colours::white.withAlpha (0.085f), glass.getX() + glass.getWidth() * 0.16f, glass.getY() - 14.0f,
                                 juce::Colours::transparentWhite, glass.getX() + glass.getWidth() * 0.62f, glass.getBottom(), true });
            g.fillRect (glass);
            g.setGradientFill ({ juce::Colours::black.withAlpha (0.75f), 0, glass.getY(), juce::Colours::transparentBlack, 0, glass.getY() + 7.0f, false });
            g.fillRect (glass.withHeight (7.0f));
        }
        g.setGradientFill ({ juce::Colours::transparentWhite, 0, glass.getCentreY(), juce::Colours::white.withAlpha (0.13f), 0, glass.getBottom(), false });
        g.drawRoundedRectangle (glass.reduced (0.7f), corner - 0.7f, 0.9f);
    }

private:
    enum class Focus { none, note, bend, master, space, warmth, brightness, drift, scale, sound, octave, allOff };
    struct Role { Focus kind = Focus::none; int index = 0; };
    struct Spring
    {
        float x = 0, v = 0;
        void step (float target, float stiffness, float damping, float dt)
        {
            for (int i = 0; i < 4; ++i) { v += (stiffness * (target - x) - damping * v) * dt * 0.25f; x += v * dt * 0.25f; }
        }
    };
    // Positions en fraction de l'écran, rayons en pixels.
    struct Particle { float x, y, vx, vy, r, vr, life, light; bool hollow; float age = 0; };
    static constexpr int points = 200;

    float value (const juce::String& id) const { return processor.state.getRawParameterValue (id)->load(); }
    int choice (const char* id) const { return juce::roundToInt (value (id)); }
    const Sound& sound() const { return sounds[(size_t) juce::jlimit (0, kNumSounds - 1, choice ("sound"))]; }
    float energyOf (Focus f) const { return focus == f ? juce::jmin (1.0f, energy * 1.8f) : 0.0f; }
    float zoomTarget() const { return std::pow (2.0f, -0.6f * value ("octave")); }
    static float columnOf (int note) { return 0.10f + 0.80f * (float) (note % kNotesPerRow) / (float) (kNotesPerRow - 1); }

    void ring (float x, float y, float r, float growth, float life, float light = 0.8f) { add ({ x, y, 0, 0, r, growth, life, light, true }); }
    void add (Particle q) { if (particles.size() < 150) particles.push_back (q); }

    void watchParameters()
    {
        const auto& all = processor.getParameters();
        for (int i = 0; i < all.size(); ++i)
        {
            const float now = all[i]->getValue(), before = seen[(size_t) i];
            if (juce::approximatelyEqual (now, before)) continue;
            seen[(size_t) i] = now;
            const auto role = roles[(size_t) i];
            if (role.kind == Focus::none || (focus == Focus::allOff && energy > 0.8f)) continue;
            if (role.kind == Focus::bend && std::abs (now - 0.5f) < 1.0e-4f) continue; // retour du levier : le ressort suffit
            const bool isNew = focus != role.kind || focusIndex != role.index || energy < 0.4f;
            focus = role.kind; focusIndex = role.index; energy = 1.0f;

            if (role.kind == Focus::sound)
                for (int k = 0; k < 4; ++k) ring (0.5f, 0.5f, 4.0f + 5.0f * (float) k, 120.0f + 30.0f * (float) k, 0.9f, 0.7f);
            else if (role.kind == Focus::octave)
                for (int k = 0; k < 14; ++k)
                    add ({ random.nextFloat(), now > before ? 1.0f : 0.0f, 0, (now > before ? -1.0f : 1.0f) * (0.9f + random.nextFloat()), 1.3f, 0, 0.9f, 0.9f, false });
            else if (role.kind == Focus::note && isNew)
                ring (columnOf (role.index / 2), 0.5f, 3, 60, 0.7f);
        }
    }

    // Lit la sortie audio et choisit le décalage qui ressemble le plus à l'image d'avant : l'onde glisse au lieu de sauter.
    void followWave (float dt)
    {
        const float rate = (float) juce::jmax (8000.0, processor.getSampleRate()) / 48000.0f;
        const int window = juce::jmin (12000, (int) (1000.0f * rate * juce::jlimit (0.2f, 4.0f, zoom.x))), search = (int) (900.0f * rate);
        const int total = window + search + 2;
        left.resize ((size_t) total); right.resize ((size_t) total);
        const auto counter = processor.scope.read (left.data(), right.data(), total);
        idle = counter == lastCounter ? idle + dt : 0.0f;
        lastCounter = counter;
        const bool stopped = idle > 0.12f; // audio coupé par l'hôte

        float peak = 0, energyL = 0, energyR = 0;
        for (int i = 0; i < total; ++i)
        {
            const float l = left[(size_t) i], r = right[(size_t) i];
            peak = juce::jmax (peak, std::abs (l), std::abs (r)); energyL += l * l; energyR += r * r;
        }
        if (stopped) peak = energyL = energyR = 0;
        loud += (peak - loud) * (1.0f - std::exp (-dt * (peak > loud ? 18.0f : 5.0f)));
        const float rmsL = std::sqrt (energyL / (float) total), rmsR = std::sqrt (energyR / (float) total);
        levelL += (rmsL - levelL) * juce::jmin (1.0f, dt * 10.0f);
        levelR += (rmsR - levelR) * juce::jmin (1.0f, dt * 10.0f);
        const float gain = stopped || loud < 1.0e-5f ? 0.0f : std::pow (loud, 0.30f) / loud; // les sons faibles restent visibles

        const auto at = [] (const std::vector<float>& x, float pos)
        {
            const int i = (int) pos; const float f = pos - (float) i;
            return x[(size_t) i] + f * (x[(size_t) i + 1] - x[(size_t) i]);
        };
        const float step = (float) window / (float) points;
        int best = 0; float bestError = 1.0e30f;
        for (int offset = 0; offset < search; offset += juce::jmax (1, (int) (3 * rate)))
        {
            float error = 0;
            for (int i = 0; i < points && error < bestError; i += 3)
            {
                const float p = (float) offset + (float) i * step;
                const float d = 0.5f * gain * (at (left, p) + at (right, p)) - 0.5f * (waveL[(size_t) i] + waveR[(size_t) i]);
                error += d * d;
            }
            if (error < bestError) { bestError = error; best = offset; }
        }

        if ((trailClock += dt) > 0.045f)
        {
            trailClock = 0;
            for (size_t k = trails.size() - 1; k > 0; --k) trails[k] = trails[k - 1];
            for (int i = 0; i < points; ++i) trails[0][(size_t) i] = 0.5f * (waveL[(size_t) i] + waveR[(size_t) i]);
        }
        const float blend = 1.0f - std::exp (-dt * 20.0f);
        const auto follow = [&] (const std::vector<float>& x, std::array<float, points>& wave)
        {
            std::array<float, points> target;
            for (int i = 0; i < points; ++i) target[(size_t) i] = gain * at (x, (float) best + (float) i * step);
            for (int pass = 0; pass < 2; ++pass) // trait souple, sans dents de scie
                for (size_t i = 1; i + 1 < target.size(); ++i) target[i] = 0.25f * (target[i - 1] + 2.0f * target[i] + target[i + 1]);
            for (size_t i = 0; i < target.size(); ++i) wave[i] += (target[i] - wave[i]) * blend;
        };
        follow (left, waveL);
        follow (right, waveR);
    }

    void emitParticles (float dt)
    {
        const auto& s = sound();
        const float presence = juce::jlimit (0.0f, 1.0f, loud * 6.0f);
        const auto due = [this, dt] (float perSecond) { return random.nextFloat() < perSecond * dt; };

        // réverbération : bulles de plus en plus larges
        const float space = juce::jmin (1.0f, value ("space") * s.reverb), touched = energyOf (Focus::space);
        if (due (touched * (4.0f + 26.0f * value ("space")) + presence * space * 1.6f))
        {
            const float big = juce::jmax (touched, 0.45f);
            add ({ 0.5f + (random.nextFloat() - 0.5f) * (0.25f + 0.7f * space), 0.5f + (random.nextFloat() - 0.5f) * 0.7f, 0, -0.02f,
                   1.5f, (10.0f + 42.0f * space) * big, 0.8f + 1.4f * space, 0.25f + 0.55f * touched, true });
        }
        // delay : la balle rebondit de gauche à droite en s'éteignant
        if (s.delay > 0 && presence > 0.05f && (echoClock += dt) > 0.44f)
        {
            echoClock = 0; echoStep = (echoStep + 1) % 6;
            const float fade = std::pow (0.45f + 0.5f * s.delayFeedback, (float) echoStep);
            const float away = 0.44f - 0.05f * (float) echoStep;
            const float x = 0.5f + (echoStep % 2 ? away : -away);
            add ({ x, 0.5f, 0, 0, 2.0f + 5.0f * fade, 0, 0.55f, presence * fade * juce::jmin (1.0f, 0.4f + s.delay), false });
            ring (x, 0.5f, 3, 34, 0.7f, 0.5f * presence * fade);
        }
        // shimmer : étincelles qui montent
        if (due (s.shimmer * presence * 26.0f))
            add ({ random.nextFloat(), 0.6f + 0.4f * random.nextFloat(), (random.nextFloat() - 0.5f) * 0.05f, -0.25f - 0.3f * random.nextFloat(),
                   0.8f + random.nextFloat(), 0, 1.5f, 0.9f, false });
        // souffle et craquements : grain
        if (due (presence * (120.0f * (s.air * 0.4f + s.hiss * 12.0f) + 14.0f * s.crackle)))
            add ({ random.nextFloat(), random.nextFloat(), 0, 0, 0.6f + 0.5f * random.nextFloat(), 0, 0.16f, 0.55f, false });
        // phaser : anneaux fins qui traversent l'écran
        if (due (s.phaser * presence * 1.3f))
            add ({ 0.0f, 0.5f, 0.32f, 0, 10.0f, 7.0f, 3.1f, 0.22f * s.phaser, true });
        // BRIGHTNESS : éclats
        if (due (energyOf (Focus::brightness) * 40.0f * value ("brightness")))
            add ({ random.nextFloat(), random.nextFloat() * 0.8f, 0, 0, 0.7f + 1.2f * random.nextFloat(), 0, 0.45f, 1.0f, false });
    }

    juce::Point<float> place (float x, float y) const { return { area.getX() + x * area.getWidth(), area.getY() + y * area.getHeight() }; }

    static void glowDot (juce::Graphics& g, juce::Point<float> c, float r, float light)
    {
        const float halo = r * 3.4f + 2.0f;
        juce::ColourGradient glow (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, light * 0.38f)), c.x, c.y, juce::Colours::transparentWhite, c.x + halo, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (2 * halo, 2 * halo).withCentre (c));
        g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, light)));
        g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
    }
    static void glowStroke (juce::Graphics& g, const juce::Path& p, float width, float light)
    {
        const float layers[4][2] { { width * 6.5f, 0.045f }, { width * 3.6f, 0.10f }, { width * 2.0f, 0.24f }, { width, 0.95f } };
        for (const auto& l : layers)
        {
            g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, l[1] * light)));
            g.strokePath (p, juce::PathStrokeType (l[0], juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    void drawParticles (juce::Graphics& g) const
    {
        for (const auto& q : particles)
        {
            const float t = q.age / q.life, light = q.light * (1.0f - t) * juce::jmin (1.0f, t * 12.0f + 0.2f);
            const auto c = place (q.x, q.y);
            if (! q.hollow) { glowDot (g, c, q.r, light); continue; }
            const auto circle = juce::Rectangle<float> (2 * q.r, 2 * q.r).withCentre (c);
            g.setColour (juce::Colours::white.withAlpha (light * 0.05f)); g.fillEllipse (circle);
            g.setColour (juce::Colours::white.withAlpha (light * 0.16f)); g.drawEllipse (circle, 4.0f);
            g.setColour (juce::Colours::white.withAlpha (light * 0.75f)); g.drawEllipse (circle, 1.1f);
        }
    }

    float bendAt (float x) const // déformation de l'onde, comme une corde tirée
    {
        float y = 0;
        for (int n = 0; n < kNumNotes; ++n)
        {
            const float d = (x - columnOf (n)) / 0.13f;
            y += bends[(size_t) n].x * std::exp (-d * d);
        }
        return y * 0.30f;
    }

    template <typename Shape> juce::Path curve (Shape&& shape) const
    {
        juce::Path p;
        for (int i = 0; i < points; ++i)
        {
            const float x = (float) i / (float) (points - 1);
            const float edge = std::sin (juce::MathConstants<float>::pi * x), window = std::sqrt (juce::jmax (0.0f, edge));
            const float breath = 0.008f * std::sin (9.0f * x + clock * 1.3f) * edge;
            const auto c = place (x, 0.5f - 0.46f * window * std::tanh (shape (i)) - breath - bendAt (x));
            if (i == 0) p.startNewSubPath (c); else p.lineTo (c);
        }
        return p;
    }

    void drawWave (juce::Graphics& g) const
    {
        const float dim = 1.0f - 0.55f * juce::jmax (energyOf (Focus::sound), energyOf (Focus::scale));
        for (size_t k = trails.size(); k-- > 0;)
        {
            const auto& t = trails[k];
            g.setColour (juce::Colours::white.withAlpha (dim * 0.10f / (float) (k + 1)));
            g.strokePath (curve ([&t] (int i) { return t[(size_t) i]; }), juce::PathStrokeType (1.0f));
        }
        if (spread.x > 0.02f) // DRIFT : l'onde se dédouble et flotte
            for (int k = 0; k < 4; ++k)
            {
                const float phase = clock * (0.7f + 0.23f * (float) k) + 1.7f * (float) k;
                g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, 0.30f * spread.x)));
                g.strokePath (curve ([&] (int i) { return waveL[(size_t) i] + 0.55f * spread.x * std::sin (phase + 0.025f * (float) i); }), juce::PathStrokeType (1.0f));
            }
        const float width = 1.35f + 3.2f * juce::jmax (0.0f, thickness.x);
        g.setColour (juce::Colours::white.withAlpha (0.42f * dim));  // canal droit : s'écarte quand le son est large
        g.strokePath (curve ([this] (int i) { return waveR[(size_t) i]; }), juce::PathStrokeType (1.0f));
        glowStroke (g, curve ([this] (int i) { return waveL[(size_t) i]; }), width, dim);
    }

    void drawFocusBehind (juce::Graphics& g) const
    {
        if (const float e = energyOf (Focus::master); e > 0) // niveaux gauche et droit
        {
            const auto bar = [&] (float x, float level)
            {
                const int lit = juce::roundToInt (14.0f * juce::jlimit (0.0f, 1.0f, std::pow (level * 2.2f, 0.45f)));
                for (int i = 0; i < 14; ++i)
                {
                    const auto c = place (x, 0.90f - 0.06f * (float) i);
                    g.setColour (juce::Colours::white.withAlpha (e * (i < lit ? 0.85f : 0.13f)));
                    g.fillRoundedRectangle (juce::Rectangle<float> (16.0f, 3.2f).withCentre (c), 1.5f);
                }
            };
            bar (0.045f, levelL); bar (0.955f, levelR);
        }
        if (const float e = energyOf (Focus::brightness); e > 0) // courbe du filtre
        {
            const float cut = 0.30f + 0.55f * value ("brightness");
            juce::Path p;
            for (int i = 0; i <= 80; ++i)
            {
                const float x = (float) i / 80.0f, over = juce::jmax (0.0f, x - cut) / 0.14f;
                const float bump = 0.10f * std::exp (-std::pow ((x - cut) / 0.05f, 2.0f));
                const auto c = place (x, 0.93f - 0.70f * (1.0f / (1.0f + over * over) + bump));
                if (i == 0) p.startNewSubPath (c); else p.lineTo (c);
            }
            glowStroke (g, p, 1.2f, 0.65f * e);
            p.lineTo (place (1, 1)); p.lineTo (place (0, 1)); p.closeSubPath();
            g.setGradientFill ({ juce::Colours::white.withAlpha (0.14f * e), 0, area.getY(), juce::Colours::transparentWhite, 0, area.getBottom(), false });
            g.fillPath (p);
        }
        if (const float e = energyOf (Focus::warmth); e > 0) // halo
        {
            const auto c = area.getCentre(); const float r = area.getWidth() * (0.18f + 0.30f * value ("warmth"));
            g.setGradientFill ({ juce::Colours::white.withAlpha (0.24f * e * value ("warmth")), c.x, c.y, juce::Colours::transparentWhite, c.x + r, c.y, true });
            g.fillRect (area);
        }
    }

    void drawFocusFront (juce::Graphics& g) const
    {
        if (const float e = energyOf (Focus::note); e > 0) // boule posée sur l'onde, à la place du potard
        {
            const float v = value (sourceId (focusIndex));
            const auto c = place (columnOf (focusIndex / 2), 0.5f);
            glowDot (g, c, 2.0f + 13.0f * v, e * 0.95f);
            g.setColour (juce::Colours::white.withAlpha (0.5f * e));
            g.drawEllipse (juce::Rectangle<float> (44, 44).withCentre (c), 1.0f);
        }
        if (const float e = energyOf (Focus::bend); e > 0)
        {
            const float x = columnOf (focusIndex);
            glowDot (g, place (x, 0.5f - bendAt (x)), 4.5f, e);
        }
        if (const float e = energyOf (Focus::scale); e > 0) // le clavier de la gamme
            for (int n = 0; n < kNotesPerRow; ++n)
            {
                const bool black = isBlackKey (noteMidi (choice ("scale"), n));
                const float pop = juce::jlimit (0.0f, 1.0f, (1.6f * (1.0f - energy)) * 9.0f - (float) n * 0.55f);
                const auto c = place (0.23f + 0.09f * (float) n, black ? 0.40f : 0.56f);
                if (black) { g.setColour (juce::Colours::white.withAlpha (e * pop)); g.drawEllipse (juce::Rectangle<float> (15, 15).withCentre (c), 1.6f); }
                else       glowDot (g, c, 8.5f * pop, e);
            }
    }

    void drawText (juce::Graphics& g) const
    {
        const auto write = [&g] (const juce::String& text, juce::Rectangle<float> r, float height, float light, juce::Justification where)
        {
            g.setFont (labelFont (height, true));
            for (float d : { 1.4f, 0.7f }) // lueur
            {
                g.setColour (juce::Colours::white.withAlpha (light * 0.10f));
                for (auto o : { juce::Point<float> (d, 0), { -d, 0 }, { 0, d }, { 0, -d } }) g.drawText (text, r + o, where, false);
            }
            g.setColour (juce::Colours::white.withAlpha (light));
            g.drawText (text, r, where, false);
        };
        const auto inner = area.reduced (11.0f, 5.0f);
        const auto name = juce::String::fromUTF8 (kSounds[(size_t) choice ("sound")].name);
        const float big = energyOf (Focus::sound);
        if (big > 0) write (name, inner, 23.0f, big, juce::Justification::centred);
        if (big < 1) write (name, inner, 12.5f, 0.62f * (1.0f - big), juce::Justification::bottomLeft);

        juce::String title;
        switch (focus)
        {
            case Focus::note:       title = juce::String (noteName (choice ("scale"), focusIndex / 2, choice ("octave"))) + (focusIndex % 2 ? " +50   " : "   ")
                                            + levelText (value (sourceId (focusIndex))); break;
            case Focus::bend:       title = juce::String (noteName (choice ("scale"), focusIndex, choice ("octave"))) + "   " + textOf (bendId (focusIndex)); break;
            case Focus::master:     title = "Master   " + textOf ("master_gain"); break;
            case Focus::space:      title = "Space   " + textOf ("space"); break;
            case Focus::warmth:     title = "Warmth   " + textOf ("warmth"); break;
            case Focus::brightness: title = "Brightness   " + textOf ("brightness"); break;
            case Focus::drift:      title = "Drift   " + textOf ("drift"); break;
            case Focus::octave:     title = "Octave   " + textOf ("octave"); break;
            case Focus::scale:      title = textOf ("scale"); break;
            case Focus::allOff:     title = "All off"; break;
            case Focus::sound:
            case Focus::none:       break;
        }
        if (title.isNotEmpty() && energy > 0) write (title, inner, 14.0f, juce::jmin (1.0f, energy * 1.8f), juce::Justification::topRight);
    }
    juce::String textOf (const juce::String& id) const { return processor.state.getParameter (id)->getCurrentValueAsText(); }

    ReverieProcessor& processor;
    const std::array<Sound, kNumSounds> sounds;
    std::vector<float> seen, left, right;
    std::vector<Role> roles;
    std::vector<Particle> particles;
    std::array<float, points> waveL {}, waveR {};
    std::array<std::array<float, points>, 4> trails {};
    std::array<Spring, kNumNotes> bends;
    Spring zoom, thickness, spread;
    Focus focus = Focus::none;
    int focusIndex = 0, echoStep = 0;
    unsigned int lastCounter = 0;
    float energy = 0, clock = 0, idle = 0, loud = 0, levelL = 0, levelR = 0, trailClock = 0, echoClock = 0;
    juce::Rectangle<float> area;
    juce::Random random;
};
}
