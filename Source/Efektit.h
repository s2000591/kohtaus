#pragma once
// Kohtauksen efektit: v0.3:n viive-, kaiku- ja leveysasetusten muunto efektiketjulle sekä efektien arvonta. Ei JUCEa.
#include "Efektiketju.h"
#include "Oletukset.h"

namespace ko
{
inline bool vanhaEfektiavain (const std::string& k) { return k == "dt" || k == "dfb" || k == "dlv" || k == "rsz" || k == "rlv" || k == "lev"; }

// Vanhat arvot (puuttuva = v0.3:n oletus) ketjuksi. Ping-pong ja Sali on säädetty niin, että ääni säilyy.
inline kfx::EfektiTila vanhoista (const std::map<std::string, double>& a)
{
    auto v = [&] (const char* k, double d) { const auto i = a.find (k); return i == a.end() ? d : i->second; };
    static const int J[7] = { 2, 5, 7, 8, 9, 10, 3 };      // v0.3:n viiveajat ek::isku-taulukossa
    kfx::EfektiTila t; const double dl = v ("dlv", .25), rl = v ("rlv", .3), le = v ("lev", 0);
    if (dl > .001) { t.valitse (kfx::epViive, 1); auto& q = t.paikka[kfx::epViive]; q.maara = dl; q.p[0] = kfx::ek::jako (J[std::clamp ((int) v ("dt", 2), 0, 6)]); q.p[1] = v ("dfb", .42); }
    if (rl > .001) { t.valitse (kfx::epKaiku, 1); auto& q = t.paikka[kfx::epKaiku]; q.maara = rl; q.p[0] = v ("rsz", .5); }
    if (le > .003) { t.valitse (kfx::epLiike, 1); t.paikka[kfx::epLiike].maara = le; }
    return t;
}
// Presetin efektit: vanhat avaimet, joiden päälle tulevat tekstinä annetut paikat (esim. "outo=raepilvi:0.4")
inline kfx::EfektiTila efektit (const Arvot& a)
{
    auto t = vanhoista (a); const auto u = kfx::EfektiTila::lue (a.fx); for (size_t i = 0; i < t.paikka.size(); ++i) if (u.paikka[i].efekti > 0) t.paikka[i] = u.paikka[i]; return t;
}

inline kfx::EfektiTila arvoEfektit (uint32_t siemen, bool padi)
{
    uint32_t x = siemen * 2654435761u + 4711; if (! x) x = 1; auto u = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (x >> 8) * (1.0 / 16777216.0); }; for (int i = 0; i < 4; ++i) u();
    kfx::EfektiTila t; auto valitse = [&] (int p, std::initializer_list<const char*> v, double lo, double hi)
    {
        const std::string id = *(v.begin() + std::min ((int) v.size() - 1, (int) (u() * (double) v.size()))); const auto& l = kfx::efektit (p); for (size_t i = 0; i < l.size(); ++i) if (id == l[i].tunnus) t.valitse (p, (int) i + 1);
        auto& q = t.paikka[(size_t) p]; q.maara = lo + (hi - lo) * u(); const auto* k = kfx::efektiKuvaus (p, q.efekti); for (size_t a = 0; a < 4; ++a) if (std::string (k->nuppi[a].laji) == "%") q.p[a] = std::clamp (q.p[a] + 0.35 * (u() - 0.5), 0.0, 0.9);       // lähelle oletusta
    };
    if (u() < (padi ? .35 : .4)) valitse (kfx::epVari, { "nauha", "putki", "konsoli", "muuntaja", "murska", "rat" }, .15, padi ? .3 : .5);
    if (u() < (padi ? .8 : .35)) valitse (kfx::epLiike, { "ensemble", "juno", "phaser", "kiertorata", "flanger" }, .25, .55);
    if (u() < .45) { if (padi) valitse (kfx::epOuto, { "raepilvi", "sointukielet", "raesirpale", "varjo", "tulivuori" }, .2, .45); else valitse (kfx::epOuto, { "raerytmi", "raesirpale", "sointukielet", "raepilvi" }, .15, .4); }
    valitse (kfx::epViive, { "perus", "perus", "kasetti", "rae", "sumu", "sointu", "bbd" }, .15, .38);
    static const int R[5] = { 5, 7, 8, 3, 10 }; t.paikka[kfx::epViive].p[0] = kfx::ek::jako (R[std::min (4, (int) (u() * 5))]);
    if (padi) valitse (kfx::epKaiku, { "sali", "kukinta", "mustaaukko", "kuoro", "katedraali", "spektri", "meri" }, .35, .55); else valitse (kfx::epKaiku, { "sali", "levy", "huone", "jousi", "valo" }, .15, .38);
    return t;
}
} // namespace ko
