#pragma once
// Parametrien luettelo ilman JUCEa: tunnus, alue, oletus. Sama taulukko ruokkii liitännäistä ja testejä.
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "Moottori.h"
#include "Kuviot.h"

namespace ko
{
struct Maar { std::string id; const char* nimi; double lo, hi, def; int laji; };      // laji: 0 liukuva, 1 valinta/kokonaisluku, 2 kytkin
constexpr int kJaot[8] = { 3, 4, 6, 8, 12, 18, 24, 48 };
constexpr int kJaksot[6] = { 1, 2, 4, 8, 16, 32 };
constexpr double kViiveet[7] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 1.0 / 3.0 };

inline const std::vector<Maar>& maaritykset()
{
    static const std::vector<Maar> v = []
    {
        std::vector<Maar> m {
            { "m_tih", "Tiheys", 0, 1, .5, 0 }, { "m_vai", "Vaihe", 0, 1, .55, 0 }, { "m_koh", "Kohtaamiset", 0, 1, .5, 0 }, { "m_sul", "Sulaminen", 0, 1, .15, 0 }, { "m_vil", "Villiys", 0, 1, 0, 0 }, { "m_kir", "Kirkkaus", 0, 1, .5, 0 },
            { "mem", "Muisti", 0, 1, 0, 0 }, { "freeze", "Jäädytä muisti", 0, 1, 0, 2 }, { "key", "Sävellaji", 0, 11, 0, 1 }, { "scale", "Asteikko", 0, 7, 0, 1 }, { "walk", "Asteet kulkevat", 0, 1, 0, 1 },
            { "swing", "Swing", 0, 1, 0, 0 }, { "cycle", "Jakso", 0, 5, 3, 1 }, { "sync", "Alkaa nuotista", 0, 1, 0, 2 }, { "latch", "Pito", 0, 1, 0, 2 },
            { "dt", "Viiveen aika", 0, 6, 2, 1 }, { "dfb", "Viiveen toisto", 0, .95, .42, 0 }, { "dlv", "Viive", 0, 1, .25, 0 }, { "rsz", "Kaiun koko", 0, 1, .5, 0 }, { "rlv", "Kaiku", 0, 1, .3, 0 }, { "gain", "Taso", 0, 1, .75, 0 } };
        static const int S[3] = { 2, 5, 7 }, O[3] = { -1, 0, 0 }, P[3] = { 2, 1, 3 }; static const double D[3] = { .45, .55, .75 };
        for (int s = 0; s < 3; ++s)
        {
            const std::string p = "p" + std::to_string (s + 1) + "_";
            for (auto& x : std::vector<Maar> { { "src", "Ääni", 0, lCount - 1, (double) S[s], 1 }, { "sav", "Sävy", 0, 1, .5, 0 }, { "muo", "Muoto", 0, 1, .4, 0 }, { "att", "Isku", 0, 1, 0, 0 }, { "dec", "Häntä", 0, 1, D[s], 0 },
                     { "okt", "Oktaavi", -3, 3, (double) O[s], 1 }, { "lvl", "Taso", 0, 1, .74, 0 }, { "pan", "Panorointi", -1, 1, 0, 0 }, { "til", "Tila", 0, 1, .2, 0 }, { "soi", "Soittaa", 0, 3, (double) P[s], 1 }, { "div", "Askel", 0, 7, 2, 1 }, { "mut", "Mykistä", 0, 1, 0, 2 } })
            { m.push_back (x); m.back().id = p + x.id; }
        }
        for (int i = 0; i < 3; ++i)
        {
            const std::string p = "r" + std::to_string (i + 1) + "_"; static const int K[3] = { 0, 1, 2 }, T[3] = { 2, 2, 1 }, V[3] = { 0, 2, 3 };
            m.push_back ({ p + "kun", "Kun", 0, 2, (double) K[i], 1 }); m.push_back ({ p + "koh", "Kohde", 0, 2, (double) T[i], 1 }); m.push_back ({ p + "tek", "Teko", 0, 9, (double) V[i], 1 }); m.push_back ({ p + "maa", "Määrä", 0, 1, i == 2 ? 0.0 : .5, 0 });
        }
        // v0.2: uudet parametrit aina listan loppuun
        for (int i = 0; i < 3; ++i) m.push_back ({ "p" + std::to_string (i + 1) + "_hai", "Häivytys", 0, 1, 0, 0 });
        for (auto& x : std::vector<Maar> { { "lev", "Leveys", 0, 1, 0, 0 }, { "vmaa", "Vektorin määrä", 0, 1, 0, 0 }, { "vx", "Vektori X", -1, 1, 0, 0 }, { "vy", "Vektori Y", -1, 1, 0, 0 }, { "vkoko", "Radan koko", 0, 1, .6, 0 }, { "vrata", "Vektorin rata", 0, raCount - 1, 1, 1 }, { "vaika", "Kierros", 0, 4, 2, 1 }, { "m_mor", "Morfaus", 0, 1, 0, 0 } }) m.push_back (x);
        return m;
    }();
    return v;
}
using Arvot = std::map<std::string, double>;
inline Arvot oletukset() { Arvot a; for (auto& m : maaritykset()) a[m.id] = m.def; return a; }
inline void lisaaTeksti (Arvot& a, const char* t) { std::stringstream s (t); std::string w; while (s >> w) if (const auto e = w.find ('='); e != std::string::npos) a[w.substr (0, e)] = std::atof (w.c_str() + e + 1); }

// f (tunnus) → arvo; kirjoittaa moottorin parametrit ja sekvensserin makrot
template <class F> void lueParam (F&& f, Param& p, kseq::Kaistat& k)
{
    static const auto ids = [] { std::vector<std::string> v; for (auto& m : maaritykset()) v.push_back (m.id); return v; }();
    size_t i = 0; auto n = [&] { return (double) f (i++, ids); };
    k.tiheys = n(); k.vaihe = n(); p.kohtaamiset = n(); p.sulaminen = n(); p.villiys = n(); p.kirkkaus = n();
    p.muisti = n(); p.jaada = n() > .5; p.avain = (int) n(); p.laji = (int) n(); p.sointu = n() < .5; p.swing = n(); k.jakso = kJaksot[std::clamp ((int) n(), 0, 5)] * kseq::kTahti;
    p.nuotista = n() > .5; p.pito = n() > .5; p.dAika = kViiveet[std::clamp ((int) n(), 0, 6)]; p.dFb = n(); p.dTaso = n(); p.kKoko = n(); p.kTaso = n(); { const double g = n(); p.ulos = g * g * 1.7778; }
    for (int s = 0; s < 3; ++s)
    {
        auto& q = p.s[(size_t) s]; q.lahde = (int) n(); q.savy = n(); q.muoto = n(); q.att = n(); q.dec = n(); q.okt = (int) std::lround (n()); q.taso = n(); q.pan = n(); q.tila = n(); q.soitto = (int) n();
        k.soittaja[(size_t) s].jako = kJaot[std::clamp ((int) n(), 0, 7)]; q.mute = n() > .5;
    }
    for (int r = 0; r < 3; ++r) { auto& q = p.r[(size_t) r]; q.kun = std::clamp ((int) n(), 0, 2); q.kohde = std::clamp ((int) n(), 0, 2); q.teko = (int) n(); q.maara = n(); }
    for (auto& q : p.s) q.hai = n();
    p.leveys = n(); p.vMaara = n(); p.vX = n(); p.vY = n(); p.vKoko = n(); p.vRata = (int) n(); p.vTahtia = 1 << std::clamp ((int) n(), 0, 4); p.morfaus = n();
}
// m = 0..1 kaikkien tilojen läpi; Kaistat morfaa kahta vierekkäistä
inline void asetaTilat (kseq::Kaistat& k, const Tilat& t, double m)
{
    const double q = std::clamp (m, 0.0, 1.0) * (t.n - 1); const int i = std::clamp ((int) q, 0, std::max (0, t.n - 2)), j = std::min (t.n - 1, i + 1);
    for (size_t s = 0; s < 3; ++s) { const int jako = k.soittaja[s].jako; const bool b = k.soittaja[s].sidottu; k.soittaja[s] = t.k[(size_t) i].s[s]; k.toinen[s] = t.k[(size_t) j].s[s]; k.soittaja[s].jako = k.toinen[s].jako = jako; k.soittaja[s].sidottu = k.toinen[s].sidottu = b; }
    k.morfaus = t.n > 1 ? q - i : 0.0; k.siemen = t.k[0].siemen;
}
inline void asetaKuvio (kseq::Kaistat& k, const Kuvio& q) { Tilat t; t.k[0] = q; asetaTilat (k, t, 0); }
} // namespace ko
