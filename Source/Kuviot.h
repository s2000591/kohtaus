#pragma once
// Kuviot tekstinä (tallennus, presetit) ja musikaalinen arvonta. Ei JUCEa.
//   soittaja = isku;sävel;ääni;sävy;pituus;muoto      esim.  X..x..x-;0 0 2 4;-;0 1 -1;21;0 2
//   isku: . tauko, - hiljainen, x tavallinen, X aksentti · ääni: - = soittajan oma, muuten lähteen numero · pituus: 0..4
//   kokonaisuus = soittaja|soittaja|soittaja|siemen
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "Aanet.h"
#include "Kaistat.h"

namespace ko
{
struct Kuvio { std::array<kseq::Soittaja, kseq::kSoittajat> s; uint32_t siemen = 1; };
enum RiviId { rIsku = 0, rSavel, rAani, rSavy, rPituus, rMuoto, rCount };
inline kseq::Rivi& rivi (kseq::Soittaja& s, int r) { return r == rIsku ? s.isku : r == rSavel ? s.savel : r == rAani ? s.aani : r == rSavy ? s.savy : r == rPituus ? s.pituus : s.muoto; }
inline const kseq::Rivi& rivi (const kseq::Soittaja& s, int r) { return rivi (const_cast<kseq::Soittaja&> (s), r); }
inline int riviMin (int r) { return r == rSavel ? -14 : r == rAani ? -1 : r == rSavy || r == rMuoto ? -4 : 0; }
inline int riviMax (int r) { return r == rIsku ? 3 : r == rSavel ? 14 : r == rAani ? lCount - 1 : 4; }
inline int riviOletus (int r) { return r == rAani ? -1 : r == rPituus ? 2 : 0; }

inline std::string kirjoita (const Kuvio& k)
{
    std::string o;
    for (auto& s : k.s)
    {
        for (int r = 0; r < rCount; ++r)
        {
            const auto& v = rivi (s, r);
            for (int i = 0; i < v.n; ++i)
            {
                const int x = v.v[(size_t) i];
                if (r == rIsku) o += ".-xX"[std::clamp (x, 0, 3)];
                else if (r == rPituus) o += (char) ('0' + std::clamp (x, 0, 4));
                else { if (i) o += ' '; o += r == rAani && x < 0 ? "-" : std::to_string (x); }
            }
            o += r == rCount - 1 ? '|' : ';';
        }
    }
    return o + std::to_string (k.siemen);
}
inline Kuvio lue (const std::string& t)
{
    Kuvio k; std::stringstream a (t); std::string p;
    for (int s = 0; s < kseq::kSoittajat; ++s)
    {
        for (int r = 0; r < rCount; ++r) { rivi (k.s[(size_t) s], r).v.fill ((int8_t) riviOletus (r)); if (r == rMuoto) k.s[(size_t) s].muoto.n = 1; }     // v0.1:n kuvioissa ei ole muoto-riviä
        if (! std::getline (a, p, '|')) continue;
        std::stringstream b (p); std::string q;
        for (int r = 0; r < rCount && std::getline (b, q, ';'); ++r)
        {
            auto& v = rivi (k.s[(size_t) s], r); int n = 0; auto put = [&] (int x) { if (n < kseq::kAskeleet) v.v[(size_t) n++] = (int8_t) std::clamp (x, riviMin (r), riviMax (r)); };
            if (r == rIsku) { for (char c : q) if (c == '.') put (0); else if (c == '-') put (1); else if (c == 'x') put (2); else if (c == 'X') put (3); }
            else if (r == rPituus) { for (char c : q) if (c >= '0' && c <= '9') put (c - '0'); }
            else { std::stringstream d (q); std::string w; while (d >> w) put (w == "-" ? riviOletus (r) : std::atoi (w.c_str())); }
            v.n = std::max (1, n);
        }
    }
    if (std::getline (a, p, '|')) k.siemen = (uint32_t) std::max (1, std::atoi (p.c_str()));
    return k;
}

// Tilat: 1..4 kuviota, joiden läpi MORFAUS kulkee. Tekstinä kauttaviivalla erotettuna, joten v0.1:n kuvio on yksi tila.
constexpr int kTiloja = 4;
struct Tilat { std::array<Kuvio, kTiloja> k; int n = 1; };
inline std::string kirjoita (const Tilat& t) { std::string o; for (int i = 0; i < t.n; ++i) o += (i ? "/" : "") + kirjoita (t.k[(size_t) i]); return o; }
inline Tilat lueTilat (const std::string& s)
{ Tilat t; std::stringstream a (s); std::string p; t.n = 0; while (t.n < kTiloja && std::getline (a, p, '/')) t.k[(size_t) t.n++] = lue (p); if (t.n == 0) { t.k[0] = lue (""); t.n = 1; } for (int i = t.n; i < kTiloja; ++i) t.k[(size_t) i] = t.k[0]; return t; }

// Muunnelma: uusi rytmi samoista aineksista. Äänet, sävyt ja pituudet säilyvät, iskut ja kaistan pituus muuttuvat, melodia kääntyy hieman.
inline Kuvio muunnelma (const Kuvio& k0, uint32_t siemen)
{
    Kuvio k = k0; uint32_t x = siemen * 2654435761u + 31; if (! x) x = 1; auto u = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (x >> 8) * (1.0 / 16777216.0); }; for (int i = 0; i < 4; ++i) u();
    for (int s = 0; s < 3; ++s)
    {
        auto& r = k.s[(size_t) s].isku; int h = 0; for (int i = 0; i < r.n; ++i) h += r.v[(size_t) i] > 0; if (h == 0) continue;
        if (r.n >= 4)
        {
            static const int D[6] = { -3, -2, -1, 1, 2, 3 }; int n = r.n + (s == 0 && r.n % 8 == 0 ? 0 : D[(int) (u() * 6)]); n = std::clamp (n, 3, kseq::kAskeleet);
            int hh = h; while (hh == h || hh < 1 || hh > n) { hh = h + (int) (u() * 7) - 3; if (n < 2) break; }
            const int rot = s == 0 ? 0 : (int) (u() * n); r.n = n; for (int i = 0; i < kseq::kAskeleet; ++i) { const int j = (i + rot) % n; r.v[(size_t) i] = (int8_t) (i < n && (j * hh) % n < hh ? (i == 0 || u() < 0.2 ? 3 : u() < 0.2 ? 1 : 2) : 0); }
        }
        auto& m = k.s[(size_t) s].savel; if (m.n > 2) { for (int i = 1; i < m.n; ++i) if (u() < 0.35) m.v[(size_t) i] = (int8_t) std::clamp (m.v[(size_t) i] + (u() < 0.5 ? 1 : -1), -7, 7); }
    }
    return k;
}

// ---------------------------------------------------------------------------------------------------------------
// Arvonta. Jokaisella soittajalla on rooli: A pitää pohjan, B kuljettaa melodiaa, C on harva ja outo. Rytmit ovat
// euklidisia, sävelet lyhyitä motiiveja soinnun sävelillä, ja lähteet valitaan roolin mukaan.
struct Lukot { bool rytmi = false, savelet = false, aanet = false, kohtaamiset = false; };
using Muutokset = std::vector<std::pair<std::string, double>>;

inline Muutokset arvoPadi (Kuvio& k, const Lukot& l, uint32_t siemen);
inline Muutokset arvo (Kuvio& k, const Lukot& l, uint32_t siemen, bool padi = false)
{
    if (padi) return arvoPadi (k, l, siemen);
    uint32_t x = siemen * 2654435761u + 12345; if (! x) x = 1;
    auto u = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (x >> 8) * (1.0 / 16777216.0); };
    auto ri = [&] (int a, int b) { return a + (int) (u() * (b - a + 1)) % std::max (1, b - a + 1); };
    auto pick = [&] (std::initializer_list<int> v) { return *(v.begin() + ri (0, (int) v.size() - 1)); };
    for (int i = 0; i < 4; ++i) u();
    Muutokset m; auto set = [&] (int s, const char* n, double v) { m.push_back ({ "p" + std::to_string (s + 1) + "_" + n, v }); };
    if (! l.rytmi)
    {
        k.siemen = (uint32_t) ri (1, 9999);
        for (int s = 0; s < 3; ++s)
        {
            auto& q = k.s[(size_t) s];
            const int n = s == 0 ? pick ({ 16, 16, 8, 12 }) : s == 1 ? pick ({ 5, 7, 9, 10, 11, 13, 16 }) : pick ({ 7, 9, 11, 13, 15, 16 });
            const int hits = std::max (1, (int) std::lround (n * (s == 0 ? 0.35 + 0.3 * u() : s == 1 ? 0.35 + 0.3 * u() : 0.12 + 0.16 * u())));
            const int rot = s == 0 ? 0 : ri (0, n - 1);
            q.isku.n = n; int bigs = 0;
            for (int i = 0; i < kseq::kAskeleet; ++i)
            {
                const int j = (i + rot) % n; const bool on = i < n && (j * hits) % n < hits;
                q.isku.v[(size_t) i] = (int8_t) (! on ? 0 : (i == 0 || (u() < 0.22 && bigs < 3)) ? 3 : u() < 0.18 ? 1 : 2); bigs += on && q.isku.v[(size_t) i] == 3;
            }
            q.pituus.n = pick ({ 1, 2, 3, 4 }); for (auto& v : q.pituus.v) v = (int8_t) (s == 0 ? pick ({ 1, 1, 2 }) : s == 1 ? pick ({ 1, 2, 2, 3 }) : pick ({ 2, 3, 3, 4 }));
            set (s, "div", s == 2 ? pick ({ 2, 4, 4, 5 }) : s == 1 ? pick ({ 2, 2, 2, 4, 3 }) : 2);
        }
        m.push_back ({ "swing", u() < 0.35 ? 0.2 + 0.4 * u() : 0.0 });
    }
    if (! l.savelet)
        for (int s = 0; s < 3; ++s)
        {
            auto& q = k.s[(size_t) s].savel; q.n = s == 0 ? pick ({ 8, 16, 4 }) : s == 1 ? pick ({ 4, 5, 6, 8 }) : pick ({ 1, 2, 3, 5 });
            int d = 0; const int motif = std::max (2, q.n / 2);
            for (int i = 0; i < kseq::kAskeleet; ++i)
            {
                if (s == 0) d = u() < 0.72 ? 0 : pick ({ 3, 1, -1, 3, 2 });
                else if (s == 1) { if (i > 0 && i % motif != 0) d = std::clamp (d + pick ({ 1, 1, -1, 2, -2, 1, -1, 3 }), -2, 6); else if (i % motif == 0) d = pick ({ 0, 0, 2, 1 }); }
                else d = pick ({ 0, 0, 2, 3, -1 });
                q.v[(size_t) i] = (int8_t) d;
            }
        }
    if (! l.aanet)
        for (int s = 0; s < 3; ++s)
        {
            const int src = s == 0 ? pick ({ lPulssi, lPulssi, lFm, lAalto, lSyke, lSupersaha, lKieli, lBitti }) : s == 1 ? pick ({ lKello, lKieli, lFm, lAalto, lSupersaha, lBitti, lPulssi, lKuoro, lKupla })
                                   : pick ({ lHaukku, lHaukku, lMetalli, lKupla, lKuoro, lKello, lBitti, lKieli });
            set (s, "src", src); set (s, "okt", s == 0 ? pick ({ -1, -2, -1 }) : s == 1 ? pick ({ 0, 1, 0 }) : pick ({ 0, 0, -1, 1 }));
            set (s, "sav", s == 0 ? 0.25 + 0.4 * u() : 0.3 + 0.5 * u()); set (s, "muo", u()); set (s, "att", s == 0 ? 0.0 : u() < 0.8 ? 0.0 : 0.3 * u());
            set (s, "dec", s == 0 ? 0.35 + 0.25 * u() : s == 1 ? 0.35 + 0.45 * u() : 0.45 + 0.4 * u());
            set (s, "soi", s == 0 ? 2 : s == 1 ? pick ({ 1, 1, 3, 0 }) : pick ({ 3, 1, 0 })); set (s, "til", s == 0 ? 0.05 : 0.2 + 0.45 * u()); set (s, "pan", s == 0 ? 0.0 : (s == 1 ? -0.35 : 0.35) * u());
            set (s, "lvl", s == 0 ? 0.80 : s == 1 ? 0.70 : 0.74); set (s, "hai", 0.0); k.s[(size_t) s].muoto.n = 1; k.s[(size_t) s].muoto.v.fill (0);
            auto& q = k.s[(size_t) s]; q.aani.n = 1; q.aani.v.fill (-1); q.savy.n = pick ({ 3, 4, 5, 7, 8 }); for (auto& v : q.savy.v) v = (int8_t) (u() < 0.45 ? 0 : ri (-2, 3));
            if (u() < (s == 0 ? 0.15 : 0.45))      // aaltosekvenssi: muutama vieras ääni askelten väliin
            {
                q.aani.n = pick ({ 3, 4, 5, 7 }); const int b = pick ({ lKello, lFm, lKupla, lBitti, lKieli, lAalto, lMetalli }), c = pick ({ lKieli, lKuoro, lPulssi, lHaukku, lAalto });
                for (int i = 0; i < kseq::kAskeleet; ++i) q.aani.v[(size_t) i] = (int8_t) (u() < 0.5 ? -1 : u() < 0.65 ? b : c);
            }
        }
    if (! l.kohtaamiset)
    {
        const int parit[6][2] = { { 0, 2 }, { 1, 2 }, { 2, 1 }, { 0, 1 }, { 2, 0 }, { 1, 0 } }; int prev = -1;
        const int first = ri (0, 1);
        for (int i = 0; i < 3; ++i)
        {
            const int pr = i == 0 ? first : i == 1 ? 1 - first + (u() < 0.5 ? 2 : 0) : ri (2, 5); int t; do t = ri (0, 9); while (t == prev || (i > 1 && t == 7)); prev = t;
            const std::string id = "r" + std::to_string (i + 1) + "_"; m.push_back ({ id + "kun", parit[pr][0] }); m.push_back ({ id + "koh", parit[pr][1] }); m.push_back ({ id + "tek", t }); m.push_back ({ id + "maa", i == 2 && u() < 0.4 ? 0.0 : 0.4 + 0.45 * u() });
        }
    }
    return m;
}
// Padiarvonta: A on kuljettava aaltosekvenssi (ristihäivytetty), B hitaasti vaihtuva matto, C harva yllätys kaukana tilassa.
inline Muutokset arvoPadi (Kuvio& k, const Lukot& l, uint32_t siemen)
{
    uint32_t x = siemen * 2654435761u + 999; if (! x) x = 1; auto u = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (x >> 8) * (1.0 / 16777216.0); }; for (int i = 0; i < 4; ++i) u();
    auto pick = [&] (std::initializer_list<int> v) { return *(v.begin() + std::min ((int) v.size() - 1, (int) (u() * (double) v.size()))); };
    Muutokset m; auto set = [&] (int s, const char* n, double v) { m.push_back ({ "p" + std::to_string (s + 1) + "_" + n, v }); }; auto g = [&] (const char* n, double v) { m.push_back ({ n, v }); };
    if (! l.rytmi)
    {
        k.siemen = 1 + (uint32_t) (u() * 9998); const int n[3] = { pick ({ 5, 7, 8, 8, 11, 16 }), pick ({ 1, 2, 3 }), pick ({ 5, 7, 9, 11 }) };
        for (int s = 0; s < 3; ++s) { auto& q = k.s[(size_t) s]; q.isku.n = n[s]; for (int i = 0; i < kseq::kAskeleet; ++i) q.isku.v[(size_t) i] = (int8_t) (s == 2 ? (i == 0 || i == n[2] - 4 ? 2 : 0) : i == 0 ? 3 : s == 0 && u() < 0.16 ? 0 : 2); q.pituus.n = 1; q.pituus.v.fill (4); }
        set (0, "div", pick ({ 2, 4, 4, 4, 5 })); set (1, "div", pick ({ 6, 7 })); set (2, "div", pick ({ 4, 6 })); g ("swing", 0); g ("m_vai", 0.6);
        g ("vrata", pick ({ 1, 2, 3, 4 })); g ("vaika", pick ({ 1, 2, 3 })); g ("vmaa", 0.35 + 0.4 * u()); g ("vkoko", 0.45 + 0.35 * u()); g ("vx", 0); g ("vy", 0);
    }
    if (! l.savelet) for (int s = 0; s < 3; ++s) { auto& q = k.s[(size_t) s].savel; q.n = s == 0 ? pick ({ 1, 3, 4, 6 }) : s == 1 ? 1 : pick ({ 2, 3 }); int d = 0; for (int i = 0; i < kseq::kAskeleet; ++i) { q.v[(size_t) i] = (int8_t) (i == 0 ? 0 : d); d = std::clamp (d + pick ({ 0, 1, 2, -1, 0 }), -1, 4); } }
    if (! l.aanet)
    {
        const int vari[3] = { pick ({ lMatto, lAalto, lLasi }), pick ({ lMatto, lKuoro, lSupersaha, lMatto }), pick ({ lKello, lLasi, lHaukku, lKieli, lKupla }) }; const int lisa[3] = { pick ({ lLasi, lKello }), pick ({ lKuoro, lPulssi, lFm }), pick ({ lMatto, lAalto, lKieli }) };
        for (int s = 0; s < 3; ++s)
        {
            set (s, "src", vari[s]); set (s, "okt", s == 1 ? pick ({ 0, -1 }) : s == 0 ? 0 : pick ({ 0, 1 })); set (s, "sav", (s == 1 ? 0.28 : 0.35) + 0.25 * u()); set (s, "muo", 0.2 + 0.6 * u()); set (s, "att", s == 1 ? 0.4 : 0); set (s, "dec", s == 2 ? 0.8 : 1.0);
            set (s, "hai", s == 0 ? 0.45 + 0.5 * u() : s == 1 ? 0.7 + 0.3 * u() : 0.0); set (s, "soi", s == 2 ? pick ({ 1, 3 }) : 0); set (s, "lvl", s == 0 ? 0.68 : s == 1 ? 0.62 : 0.55); set (s, "til", s == 2 ? 0.7 : 0.4); set (s, "pan", s == 2 ? 0.5 * u() - 0.25 : 0.0);
            auto& q = k.s[(size_t) s]; q.aani.n = 1; q.aani.v.fill (-1); q.savy.n = pick ({ 3, 5, 7 }); for (auto& v : q.savy.v) v = (int8_t) pick ({ -1, 0, 0, 1, 2 }); q.muoto.n = pick ({ 4, 5, 6, 7 }); for (auto& v : q.muoto.v) v = (int8_t) (s == 2 ? 0 : pick ({ -4, -2, -1, 0, 1, 3, 4 }));
            if (s == 0) { q.aani.n = pick ({ 4, 5, 7, 8 }); for (auto& v : q.aani.v) v = (int8_t) (u() < 0.45 ? -1 : lisa[(size_t) pick ({ 0, 1, 2 })]); }
        }
        g ("lev", 0.3 + 0.4 * u()); g ("rlv", 0.4 + 0.2 * u()); g ("rsz", 0.65 + 0.2 * u()); g ("m_sul", 0.2);
    }
    if (! l.kohtaamiset)
    {
        static const int P[3][2] = { { 2, 0 }, { 0, 1 }, { 1, 2 } }; const int T[3] = { pick ({ 5, 7, 4 }), pick ({ 1, 3, 0 }), pick ({ 2, 5, 7 }) };
        for (int i = 0; i < 3; ++i) { const std::string id = "r" + std::to_string (i + 1) + "_"; g ((id + "kun").c_str(), P[i][0]); g ((id + "koh").c_str(), P[i][1]); g ((id + "tek").c_str(), T[i]); g ((id + "maa").c_str(), T[i] == 0 ? 0.2 : 0.3 + 0.3 * u()); }
    }
    return m;
}
} // namespace ko
