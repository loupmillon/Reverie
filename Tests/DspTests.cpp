#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include "dsp/DroneEngine.h"
using namespace reverie;

static int failures = 0;
#define CHECK(cond, msg) do { const bool passed_ = (cond); std::printf ("%s %s\n", passed_ ? "[OK]  " : "[FAIL]", msg); if (! passed_) ++failures; } while (0)

struct Out { std::vector<float> l, r; float peak (size_t a = 0) const { float p = 0; for (size_t i = a; i < l.size(); ++i) p = std::max ({ p, std::abs (l[i]), std::abs (r[i]) }); return p; } };

static Out render (DroneEngine& e, const EngineParams& p, int n, int block = 256)
{
    Out o; o.l.resize ((size_t) n); o.r.resize ((size_t) n);
    for (int i = 0; i < n; i += block) e.process (o.l.data() + i, o.r.data() + i, std::min (block, n - i), p);
    return o;
}
static std::unique_ptr<DroneEngine> make (double sr, const EngineParams& p)
{
    auto e = std::make_unique<DroneEngine>(); e->prepare (sr, p); return e;
}
static float maxStep (const std::vector<float>& x) { float m = 0; for (size_t i = 1; i < x.size(); ++i) m = std::max (m, std::abs (x[i] - x[i - 1])); return m; }

int main()
{
    // Fréquences
    const double ref[7] { 146.832, 164.814, 174.614, 195.998, 220.0, 233.082, 261.626 }; // rangée grave, gamme par défaut
    bool f = true, micro = true;
    for (int i = 0; i < kNumNotes; ++i)
    {
        f = f && std::abs (sourceFrequency (2 * i) - ref[i % 7] * (i < 7 ? 1 : 2)) < 0.002;
        micro = micro && std::abs (1200.0 * std::log2 (sourceFrequency (2 * i + 1) / sourceFrequency (2 * i)) - 50.0) < 1e-9;
    }
    CHECK (f, "frequences des 14 notes en re mineur, seconde rangee a l'octave");
    CHECK (micro, "variantes a +50 cents");

    // Gammes
    {
        bool shape = true, unique = true;
        for (int s = 0; s < kNumScales; ++s)
        {
            const int third = noteMidi (s, 2) - noteMidi (s, 0);
            shape = shape && third == (kScales[(size_t) s].minor ? 3 : 4) && noteMidi (s, 0) % 12 == kScales[(size_t) s].tonic
                          && noteMidi (s, 7) - noteMidi (s, 0) == 12;
            for (int n = 1; n < kNumNotes; ++n) unique = unique && noteMidi (s, n) > noteMidi (s, n - 1);
        }
        CHECK (shape, "24 gammes : tonique, tierce et octave");
        CHECK (unique, "aucune note en double dans aucune gamme");
    }

    EngineParams p;
    { auto e = make (48000, p); CHECK (render (*e, p, 48000).peak() == 0.0f, "silence exact au chargement"); }

    // Accordage sans drift, puis drift borné
    {
        EngineParams q; q.drift = 0;
        auto e = make (48000, q); render (*e, q, 4096);
        bool exact = true;
        for (int i = 0; i < kNumSources; ++i) exact = exact && std::abs (e->voice (i).getCurrentHz() - sourceFrequency (i)) < 1e-6;
        CHECK (exact, "accordage exact quand drift = 0 (sources silencieuses comprises)");
        q.drift = 1; e = make (48000, q);
        double worst = 0;
        for (int b = 0; b < 3000; ++b)
        {
            render (*e, q, 512, 512);
            for (int i = 0; i < kNumSources; ++i) worst = std::max (worst, std::abs (1200.0 * std::log2 (e->voice (i).getCurrentHz() / sourceFrequency (i))));
        }
        CHECK (worst <= 2.0001 && worst > 0.5, "drift borne a +/-2 cents");
    }

    // Continuité de phase : une source silencieuse évolue comme une source ouverte
    {
        EngineParams a, b; b.level[8] = 1.0f;
        auto ea = make (48000, a); auto eb = make (48000, b);
        const double start = ea->voice (8).getPhase();
        render (*ea, a, 100000); render (*eb, b, 100000);
        CHECK (ea->voice (8).getPhase() == eb->voice (8).getPhase() && ea->voice (8).getPhase() != start, "phase continue pendant le silence");
    }

    // Indépendance : la somme des rendus isolés égale le rendu commun (sans limiteur actif)
    {
        EngineParams a, b, c; a.space = b.space = c.space = 0;
        a.level[0] = 0.7f; b.level[9] = 0.6f; c.level[0] = 0.7f; c.level[9] = 0.6f;
        auto ea = make (48000, a); auto eb = make (48000, b); auto ec = make (48000, c);
        const auto x = render (*ea, a, 24000), y = render (*eb, b, 24000), z = render (*ec, c, 24000);
        float err = 0;
        for (size_t i = 0; i < z.l.size(); ++i) err = std::max (err, std::abs (z.l[i] - x.l[i] - y.l[i]));
        CHECK (err < 1.0e-5f && z.peak() > 0.01f, "volumes independants");
    }

    // Clics : ouverture et fermeture brutales des paramètres
    {
        EngineParams q; q.space = 0;
        auto e = make (48000, q);
        EngineParams on = q; on.level[4] = 1.0f;
        render (*e, q, 1000);
        auto attack = render (*e, on, 4800); auto steady = render (*e, on, 48000); auto rel = render (*e, q, 4800);
        const float ref2 = maxStep (steady.l) * 1.1f;
        CHECK (maxStep (attack.l) <= ref2 && maxStep (rel.l) <= ref2, "pas de discontinuite a l'ouverture et a la fermeture");
        CHECK (render (*e, q, 48000).peak (24000) == 0.0f, "zero numerique exact apres fermeture (SPACE = 0)");
    }

    // Changement de gamme en plein son : phase continue, pas de saut, arrivée exacte
    {
        EngineParams q; q.space = 0; q.drift = 0; q.level[0] = q.level[8] = 1.0f;
        auto e = make (48000, q); render (*e, q, 24000);
        const float before = maxStep (render (*e, q, 24000).l);
        bool smooth = true, exact = true;
        for (int s = 0; s < kNumScales; ++s)
        {
            q.scale = s;
            const double phase = e->voice (0).getPhase();
            e->process (std::vector<float> (1).data(), std::vector<float> (1).data(), 1, q);
            double moved = e->voice (0).getPhase() - phase; if (moved < 0) moved += 2.0;
            smooth = smooth && moved < 0.02 && maxStep (render (*e, q, 9600).l) < before * 2.5f; // l'aigu a une pente plus forte
            for (int i = 0; i < kNumSources; ++i) exact = exact && std::abs (e->voice (i).getCurrentHz() - sourceFrequency (i, s)) < 1e-6;
        }
        CHECK (smooth, "changement de gamme sans saut de phase ni discontinuite");
        CHECK (exact, "accordage exact apres chaque changement de gamme");

        q.scale = kDefaultScale; exact = smooth = true;
        int from = 0;
        for (int o : { 1, 2, 3, -2, 9, 0 })
        {
            const int highest = std::max (from, std::min (o, kMaxOctave)); from = std::min (o, kMaxOctave); // le glissando part de l'octave precedente
            q.octave = o;
            const float loudest = maxStep (render (*e, q, 9600).l);
            smooth = smooth && loudest < before * std::pow (2.0f, (float) highest + 1.6f);
            const double want = std::pow (2.0, std::min (o, kMaxOctave));
            for (int i = 0; i < kNumSources; ++i) exact = exact && std::abs (e->voice (i).getCurrentHz() / sourceFrequency (i) - want) < 1e-9;
        }
        CHECK (exact && smooth, "decalage d'octave exact, borne a -2 / +3, sans discontinuite");
    }

    // Pitch bend : +/-200 cents, la note seule, sans clic, retour exact
    {
        EngineParams q; q.space = 0; q.drift = 0; q.level[0] = 1.0f;
        auto e = make (48000, q); render (*e, q, 24000);
        const float before = maxStep (render (*e, q, 24000).l);
        const auto cents = [&] (int i) { return 1200.0 * std::log2 (e->voice (i).getCurrentHz() / sourceFrequency (i)); };
        bool exact = true, smooth = true;
        for (float b : { 200.0f, -200.0f, 37.0f, 900.0f, 0.0f })
        {
            q.bend[0] = q.bend[13] = b;
            smooth = smooth && maxStep (render (*e, q, 9600).l) < before * 1.3f;
            const double want = std::min (b, 200.0f);
            for (int i = 0; i < kNumSources; ++i) exact = exact && std::abs (cents (i) - (i == 0 || i == 26 ? want : 0.0)) < 1e-3;
        }
        CHECK (exact, "pitch bend exact, borne a +/-200 cents, sans effet sur les autres sources");
        CHECK (smooth, "pitch bend sans discontinuite");
    }

    // Sons : tous audibles, stables, de volume comparable, et silence exact une fois fermés
    {
        bool ok = true; double low = 1e9, high = 0;
        for (int s = 0; s < kNumSounds; ++s)
        {
            EngineParams q; q.space = 0; q.sound = s; q.level[0] = q.level[4] = q.level[8] = 0.8f;
            auto e = make (48000, q); render (*e, q, 9600);
            const auto o = render (*e, q, 240000);
            double rms = 0; for (size_t i = 0; i < o.l.size(); ++i) rms += (double) o.l[i] * o.l[i] + (double) o.r[i] * o.r[i];
            rms = std::sqrt (rms / (2.0 * o.l.size())); low = std::min (low, rms); high = std::max (high, rms);
            q.level.fill (0); render (*e, q, 48000 * 9);
            ok = ok && std::isfinite (rms) && render (*e, q, 4800).peak() < 1.0e-4f; // les echos s'eteignent
        }
        std::printf ("info  ecart de volume entre sons : %.1f dB\n", 20 * std::log10 (high / low));
        CHECK (ok && low > 0.005 && high < low * 2.0, "tous les sons : audibles, stables, volumes proches, silence apres fermeture");

        EngineParams q; q.space = 0; q.level[4] = 1.0f; q.sound = 1;
        auto e = make (48000, q); render (*e, q, 24000);
        const float a = maxStep (render (*e, q, 24000).l);
        q.sound = 4; const float during = maxStep (render (*e, q, 14400).l), b = maxStep (render (*e, q, 48000).l);
        CHECK (during <= std::max (a, b) * 1.1f, "passage d'un son a l'autre sans discontinuite");
    }

    // Shimmer et echos : tout ouvert, SPACE au maximum, le niveau ne s'emballe pas et la queue s'eteint
    {
        bool ok = true;
        for (int s = 0; s < kNumSounds; ++s)
        {
            if (makeSounds()[(size_t) s].shimmer <= 0.0f && makeSounds()[(size_t) s].delay <= 0.3f) continue;
            EngineParams q; q.sound = s; q.space = q.brightness = q.warmth = 1; q.masterDb = -20; q.level.fill (1.0f);
            auto e = make (48000, q); render (*e, q, 96000);
            const float early = render (*e, q, 48000).peak(); render (*e, q, 48000 * 4);
            ok = ok && render (*e, q, 48000).peak() < early * 2.0f;
            q.level.fill (0); render (*e, q, 48000 * 10);
            ok = ok && render (*e, q, 48000).peak() < 1.0e-4f;
        }
        CHECK (ok, "shimmer et echos stables, queue qui s'eteint");
    }

    // Queue de réverbération
    {
        EngineParams q; q.level[2] = 1.0f;
        auto e = make (48000, q); render (*e, q, 96000);
        EngineParams off; 
        render (*e, off, 4800);
        const auto early = render (*e, off, 48000);
        render (*e, off, 48000 * 6);
        const auto late = render (*e, off, 48000);
        CHECK (early.peak() > 0.005f && late.peak() < early.peak() * 0.1f, "la reverberation continue puis s'eteint");
    }

    // Toutes les sources au maximum, toutes fréquences et tailles de buffer
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        EngineParams q; q.level.fill (1.0f); q.masterDb = 6; q.warmth = q.brightness = q.drift = 1; q.space = 1;
        bool ok = true; float peak = 0;
        for (int block : { 1, 32, 441, 4096 })
        {
            auto e = make (sr, q);
            const auto o = render (*e, q, (int) sr * 2, block);
            for (size_t i = 0; i < o.l.size(); ++i) ok = ok && std::isfinite (o.l[i]) && std::isfinite (o.r[i]);
            peak = std::max (peak, o.peak());
        }
        char msg[96]; std::snprintf (msg, sizeof msg, "stable a %.0f Hz, crete %.2f dBFS", sr, 20 * std::log10 (peak));
        CHECK (ok && peak <= OutputProtection::ceiling + 1e-6f && peak > 0.1f, msg);
    }

    {
        EngineParams q; q.level.fill (std::nanf (""));
        auto e = make (48000, q);
        CHECK (render (*e, q, 4800).peak() == 0.0f, "entrees NaN neutralisees");
    }

    // Niveaux par défaut (information) et charge CPU
    for (int count : { 1, 4, 14, 28 })
    {
        EngineParams q; for (int i = 0; i < count; ++i) q.level[(size_t) (i * kNumSources / count)] = 1.0f;
        auto e = make (48000, q);
        const auto t0 = std::chrono::steady_clock::now();
        const auto o = render (*e, q, 480000);
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        double rms = 0; for (float v : o.l) rms += (double) v * v;
        std::printf ("info  %2d source(s) : RMS %.1f dBFS, crete %.1f dBFS, CPU %.1f %% d'un coeur\n",
                     count, 10 * std::log10 (rms / o.l.size()), 20 * std::log10 (o.peak()), sec * 10);
    }

    std::printf ("\n%d echec(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
