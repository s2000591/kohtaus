#pragma once
// Kohtauksen moottori (ei JUCEa): kolme soittajaa, kolme kohtaamista, makrot, kaiut.
#include <array>
#include <memory>
#include <vector>
#include "Aanet.h"
#include "Delays.h"
#include "Fx.h"
#include "Harmonia.h"
#include "Kaistat.h"
#include "Kohtaaminen.h"
#include "Reverbs.h"
#include "SafetyChain.h"

namespace ko
{
constexpr int kSoittajat = kseq::kSoittajat, kSuhteet = 3, kAania = 14;
enum Soitto { sSointu = 0, sArppi, sMatalin, sYlin, sKaikki };

struct SoittajaP { int lahde = 0, soitto = 0, okt = 0; double savy = 0.5, muoto = 0.5, att = 0, dec = 0.5, taso = 0.8, pan = 0, tila = 0.2; bool mute = false; double hai = 0; };
// Vektori: piste kolmiossa, jonka kulmissa ovat soittajat (A ylävasen, B yläoikea, C alhaalla). Rata kiertää tempossa.
enum Rata { raPaikallaan = 0, raYmpyra, raKahdeksikko, raKolmio, raVaellus, raCount };
inline void vektoriPiste (int rata, double kierros, double koko, double& x, double& y)
{
    const double a = 2 * 3.14159265358979 * kierros; double dx = 0, dy = 0;
    if (rata == raYmpyra) { dx = std::sin (a); dy = std::cos (a); }
    else if (rata == raKahdeksikko) { dx = std::sin (a); dy = std::sin (2 * a) * 0.8; }
    else if (rata == raKolmio) { static const double c[3][2] = { { -.87, .5 }, { .87, .5 }, { 0, -1 } }; double q = (kierros - std::floor (kierros)) * 3; const int i = std::min (2, (int) q); q -= i; q = q * q * (3 - 2 * q); dx = c[i][0] * (1 - q) + c[(i + 1) % 3][0] * q; dy = c[i][1] * (1 - q) + c[(i + 1) % 3][1] * q; }
    else if (rata == raVaellus) { dx = 0.6 * std::sin (a) + 0.5 * std::sin (3 * a + 1.1); dy = 0.6 * std::cos (2 * a + 0.4) + 0.5 * std::sin (5 * a); }
    x = std::clamp (x + dx * koko, -1.0, 1.0); y = std::clamp (y + dy * koko, -1.0, 1.0);
}
inline void vektoriTasot (double x, double y, double maara, double* g)
{
    static const double c[3][2] = { { -.87, .5 }, { .87, .5 }, { 0, -1 } }; double w[3], s = 0;
    for (int i = 0; i < 3; ++i) { w[i] = std::max (0.0, 1.0 / 3 + 2.0 / 3 * (x * c[i][0] + y * c[i][1])); s += w[i]; }
    for (int i = 0; i < 3; ++i) g[i] = 1 - maara + maara * std::min (1.45, std::sqrt (3.0 * w[i] / std::max (1e-6, s)));
}

struct SuhdeP { int kun = 0, kohde = 1, teko = 0; double maara = 0; };
struct Param
{
    std::array<SoittajaP, kSoittajat> s; std::array<SuhdeP, kSuhteet> r;
    double kohtaamiset = 0.5, sulaminen = 0.2, villiys = 0, kirkkaus = 0.5, muisti = 0;
    int avain = 0, laji = 0; bool sointu = true, jaada = false, nuotista = false, pito = false;
    double swing = 0, dAika = 0.75, dFb = 0.4, dTaso = 0.3, kKoko = 0.5, kTaso = 0.3, ulos = 1;
    double leveys = 0, vMaara = 0, vX = 0, vY = 0, vKoko = 0.6; int vRata = 0, vTahtia = 4; double morfaus = 0;
};

class Moottori
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; kfx::Aaltopankki::get(); uint32_t s = 1;
        for (auto& v : aani) for (auto& a : v) a.prepare (fs, s++);
        for (auto& k : teko) k.prepare (fs);
        viive.prepare (fs, 2.5); viive.setMode (1); viive.setFilters (170, 7500); sali.prepare (fs); turva.prepare (fs); kuoro.prepare (fs);
        held.reserve (32); sorted.reserve (32); for (auto& w : kimmo) w.n = 0; lastTick = -999999; vapaa = 0; tilt[0] = tilt[1] = 0; kM.fill (0.8);
        for (auto& x : post) x = 0;
    }
    kseq::Kaistat kaistat;                       // kuvio ja sekvensserimakrot
    std::array<double, kSuhteet> jaadytetty {};  // muistin talletettu tila (JÄÄDYTÄ)
    void set (const Param& q) { if (p.pito && ! q.pito && alhaalla == 0) kaikkiPois(); p = q; kaistat.pituusKerroin = 0.75 + std::pow (q.sulaminen, 1.5) * 2.6; for (size_t i = 0; i < kSuhteet; ++i) suhde[i] = { q.r[i].kun, q.r[i].kohde }; for (size_t i = 0; i < kSoittajat; ++i) kaistat.soittaja[i].sidottu = kaistat.toinen[i].sidottu = q.s[i].hai > 0.005; kuoro.set (q.leveys); }
    void setOma (int i, std::shared_ptr<const OmaSample> s) { std::swap (oma[(size_t) i], s); }

    void noteOn (int n, double v)
    {
        if (p.pito && alhaalla == 0) held.clear();
        ++alhaalla; for (auto& h : held) if (h.first == n) { h.second = v; return; }
        if (held.size() >= 16) return;
        const bool eka = held.empty(); held.push_back ({ n, v }); jarjesta();
        if (eka) { if (! isanta) { vapaa = 0; lastTick = -1; } else myohassa = true; }
    }
    void noteOff (int n)
    {
        alhaalla = std::max (0, alhaalla - 1); if (p.pito) return;
        for (size_t i = 0; i < held.size(); ++i) if (held[i].first == n) { held.erase (held.begin() + (long) i); break; }
        jarjesta(); if (held.empty()) lopeta();
    }
    void kaikkiPois() { alhaalla = 0; held.clear(); sorted.clear(); lopeta(); }
    void bend (double semi) { taive = std::pow (2.0, semi / 12.0); }

    // ppq = lohkon alun paikka neljäsosina, kun isäntä soi; muuten kello kulkee vapaasti ensimmäisestä nuotista
    void process (float* L, float* R, int n, double bpm, bool soi, double ppq)
    {
        bpm = std::clamp (bpm, 20.0, 400.0); const bool kayta = soi && ! p.nuotista;
        if (kayta != isanta) { isanta = kayta; lastTick = -999999; if (! kayta) vapaa = 0; }
        const double inc = bpm / 60.0 / fs; spt = 1.0 / (inc * kseq::kTikit);
        paivita (bpm);
        for (int i = 0; i < n; ++i)
        {
            const double pos = kayta ? ppq + i * inc : vapaa;
            if (! held.empty())
            {
                const long tk = (long) std::floor (warp (pos) * kseq::kTikit + 1.0e-4);
                if (tk != lastTick)
                {
                    if (tk != lastTick + 1) myohassa = myohassa || lastTick < 0;
                    lastTick = tk; tikki (tk, bpm);
                }
                else if (myohassa) tikki (tk, bpm);
                vapaa += inc;
            }
            if ((i & 31) == 0)
            {
                vx = p.vX; vy = p.vY; vektoriPiste (p.vRata, (kayta || ! held.empty() ? pos : vapaa) / (4.0 * std::max (1, p.vTahtia)), p.vKoko, vx, vy);
                vektoriTasot (vx, vy, p.vMaara, vg);
            }
            ++kello;
            float l, r; nayte (l, r); L[i] = l; R[i] = r;
        }
        turva.process (L, R, n);
        nayttoTikki = held.empty() ? -1 : lastTick;
    }

    // näyttöä varten
    long nayttoTikki = -1;
    bool portti (int i) const { return ! held.empty() && kohtaamiset.portti (i); }
    double muisti (int i) const { return p.jaada ? jaadytetty[(size_t) i] : kohtaamiset.muisti (i); }
    int osumia (int i) const { return osuma[(size_t) i]; }
    double tasoOf (int s) const { return mittari[(size_t) s]; }
    double vektoriX() const { return vx; }
    double vektoriY() const { return vy; }
    int soiviaAania() const { int c = 0; for (auto& v : aani) for (auto& a : v) c += a.active(); return c; }

private:
    static double warpS (double pos, double s) { const double e = pos * 2.0, b = std::floor (e), x = e - b; return (b + (x < s ? 0.5 * x / s : 0.5 + 0.5 * (x - s) / (1 - s))) * 0.5; }
    double warp (double pos) const { return p.swing > 0.001 ? warpS (pos, 0.5 + 0.22 * p.swing) : pos; }
    void jarjesta() { sorted.clear(); for (auto& h : held) sorted.push_back (h.first); std::sort (sorted.begin(), sorted.end()); }
    void lopeta() { for (auto& v : aani) for (auto& a : v) if (a.active()) a.release(); for (auto& k : kimmo) k.n = 0; }

    void paivita (double bpm)
    {
        viive.set (std::clamp (p.dAika * 60.0 / bpm, 0.02, 2.4), 1.0, p.dFb, 1.0);
        sali.set (0.35 + 0.6 * p.kKoko, 0.6 * std::pow (16.0, p.kKoko), 0.35 + 0.4 * p.kirkkaus, 0.8, 0.3, 0.75, 0.25, 1.0);
        for (int i = 0; i < kSuhteet; ++i)
        {
            const auto& r = p.r[(size_t) i];
            const double m = p.muisti > 0 ? p.muisti * muisti (i) : 0.0;
            teko[(size_t) i].set (r.teko, std::clamp (r.maara * p.kohtaamiset * 2.0 * (1.0 + 0.35 * m), 0.0, 1.0));
            teko[(size_t) i].setEcho (0.75 * 60.0 / bpm);
        }
        tiltK = 1.0 - std::exp (-2 * 3.14159265 * std::min (fs * 0.45, 2200.0 * std::pow (2.0, std::min (1.0, p.kirkkaus * 2.0) * 3.2)) / fs);
    }

    void tikki (long tk, double)
    {
        kohtaamiset.tick (kaistat, suhde, tk);
        const bool ota = myohassa; myohassa = false;
        for (int s = 0; s < kSoittajat; ++s)
        {
            kseq::Askel a; long at = tk; bool uusi = kaistat.askel (s, tk, a);
            // ensimmäinen kosketin hieman askeleen jälkeen: soitetaan askel silti (alle 40 ms myöhässä)
            for (long b = 1; ! uusi && ota && b * spt < 0.04 * fs; ++b) { at = tk - b; uusi = kaistat.askel (s, at, a); }
            if (uusi) soita (s, at, a, 1.0);
        }
        for (int i = 0; i < kSuhteet; ++i)
            if (kohtaamiset.alkoi (i) && p.r[(size_t) i].maara > 0.001)
            {
                ++osuma[(size_t) i]; const int s = p.r[(size_t) i].kohde, n = teko[(size_t) i].kimmot();
                if (n > 1 && viim[(size_t) s].pituus > 0)
                { auto& k = kimmo[(size_t) s]; k.n = n - 1; k.vali = std::max (0.022 * fs, (double) kaistat.soittaja[(size_t) s].jako * spt * std::max (1.0, std::round (std::min (viim[(size_t) s].pituus, 4 * kaistat.soittaja[(size_t) s].jako) / (double) kaistat.soittaja[(size_t) s].jako)) / n); k.t = k.vali; k.v = 0.8; }
            }
    }

    void soita (int s, long tk, const kseq::Askel& a, double kerroin)
    {
        if (sorted.empty()) return;
        viim[(size_t) s] = a; viimT[(size_t) s] = tk;
        const auto& q = p.s[(size_t) s];
        int nuotit[6], n = 0;
        switch (q.soitto)
        {
            case sArppi: nuotit[n++] = sorted[(size_t) (kaistat.jarjestys (s, tk) % (int) sorted.size())]; break;
            case sMatalin: nuotit[n++] = sorted.front(); break;
            case sYlin: nuotit[n++] = sorted.back(); break;
            default: for (int x : sorted) if (n < 5) nuotit[n++] = x; break;
        }
        int aste = a.aste, kroma = 0; double savy = q.savy + a.savy * 0.11 + (p.kirkkaus - 0.5) * 0.9;
        if (p.villiys > 0.01 && a.arpa < p.villiys * 0.9)
        {
            const int k = p.sointu ? std::max (3, (int) sorted.size()) : asteikko (p.laji).n;
            static const int hypyt[6] = { 1, -1, 2, 0, 3, -2 };
            const int h = std::min (5, (int) (a.arpa2 * (2.0 + 4.0 * p.villiys)));
            aste += h == 3 ? k : hypyt[h];                                                  // sävel naapuriin tai oktaavi ylös
            if (p.villiys > 0.75 && a.arpa2 > 1.0 - (p.villiys - 0.75) * 1.6) kroma = a.arpa < 0.4 ? 1 : -1;   // vasta aivan lopussa ulos soinnusta
            savy += (a.arpa2 - 0.5) * 0.5 * p.villiys;
        }
        const double haly = velocity();
        const double sp = kaistat.soittaja[(size_t) s].jako * spt / fs;
        for (int i = 0; i < n; ++i)
        {
            int m = p.sointu ? soinnulla (sorted, nuotit[i], aste, p.avain, p.laji) : asteikolla (nuotit[i], aste, p.avain, p.laji);
            m = std::clamp (m + kroma + 12 * q.okt, 0, 127);
            Nuotti t; t.lahde = a.aani >= 0 && a.aani < lCount ? a.aani : q.lahde; t.hz = hz (m);
            t.voima = std::clamp ((a.voima == 3 ? 1.0 : a.voima == 2 ? 0.72 : 0.36) * (0.45 + 0.55 * haly) * kerroin * a.vahvuus, 0.0, 1.0);
            t.savy = std::clamp (savy + (a.voima == 3 ? 0.08 : 0.0), 0.0, 1.0); t.muoto = std::clamp (q.muoto + a.muoto * 0.11, 0.0, 1.0);
            t.pituus = std::max (0.012, a.pituus * spt / fs);
            t.att = 0.001 + 0.9 * std::pow (q.att, 2.5) + std::pow (p.sulaminen, 2.5) * std::min (0.9, sp * 1.5);
            t.pito = q.dec > 0.985; t.dec = 0.02 * std::pow (150.0, q.dec); t.rel = std::max (0.012, std::min (1.2, t.dec * 0.5)) + 1.6 * std::pow (p.sulaminen, 2.0);
            if (q.hai > 0.005)      // aaltosekvenssi: askel häipyy seuraavaan, joka alkaa samalla hetkellä kun tämä alkaa hiljetä
            {
                t.hai = std::max (0.004, q.hai * sp); t.aika = (double) kello / fs; t.pito = true;
                t.pituus = (at0 (a) ? a.pituus * spt : kaistat.seuraavaan (s, tk) * spt) / fs;
            }
            t.pan = n > 1 ? 0.7 * (2.0 * i / (n - 1.0) - 1.0) : 0.0;
            if (n > 1) t.voima *= 1.0 / std::sqrt (0.4 + 0.6 * n);
            viimHz[(size_t) s] = t.hz; aloita (s, t);
        }
    }
    static bool at0 (const kseq::Askel& a) { return a.pituus < kseq::kSidottu; }   // kimpoava toisto antaa oman pituutensa
    double velocity() const { double v = 0; for (auto& h : held) v += h.second; return held.empty() ? 1.0 : v / (double) held.size(); }
    void aloita (int s, const Nuotti& t)
    {
        auto& v = aani[(size_t) s]; Aani* best = nullptr; int vapaita = 0;
        for (auto& a : v) if (! a.active()) { ++vapaita; best = &a; }
        if (vapaita <= 1) { Aani* o = nullptr; for (auto& a : v) if (a.active() && (o == nullptr || a.age < o->age)) o = &a; if (o != nullptr) { if (best == nullptr) best = o; else o->steal(); } }
        if (best != nullptr) { best->age = ++ika; best->start (t, oma[(size_t) s]); }
    }

    void nayte (float& outL, float& outR)
    {
        // kimpoavat nuotit
        for (int s = 0; s < kSoittajat; ++s)
        {
            auto& k = kimmo[(size_t) s];
            if (k.n > 0 && (k.t -= 1.0) <= 0) { k.t += k.vali; --k.n; auto a = viim[(size_t) s]; a.pituus = std::max (1, (int) (k.vali / spt)); const auto muistiin = viim[(size_t) s]; soita (s, viimT[(size_t) s], a, k.v); viim[(size_t) s] = muistiin; k.v *= 0.86; }
        }
        if (--ctl < 0)
        {
            ctl = 15;
            for (int s = 0; s < kSoittajat; ++s)
            {
                double b = taive;
                for (int i = 0; i < kSuhteet; ++i)
                {
                    const auto& r = p.r[(size_t) i]; const double m = teko[(size_t) i].tarttuma();
                    if (m > 0 && r.kohde == s && r.kun != s && portti (i))
                    { double x = std::log2 (viimHz[(size_t) r.kun] / viimHz[(size_t) s]); x -= std::round (x); b *= std::pow (2.0, x * std::min (1.0, m * 1.4)); }      // lähimpään oktaaviin
                }
                for (auto& a : aani[(size_t) s]) if (a.active()) a.setBend (b);
            }
            for (int i = 0; i < kSuhteet; ++i) { double f = viimHz[(size_t) p.r[(size_t) i].kun]; while (f < 80) f *= 2; teko[(size_t) i].setPitch (f); }
        }
        double x[kSoittajat][2];
        for (int s = 0; s < kSoittajat; ++s)
        {
            double l = 0, r = 0;
            for (auto& a : aani[(size_t) s]) if (a.active()) { const double y = a.tick(), q = a.pan() * 0.5; l += y * (1 - q); r += y * (1 + q); }
            x[s][0] = l; x[s][1] = r;
        }
        // Kohtaamiset. Muuttaja on toisen soittajan edellinen valmis näyte, joten kaksisuuntainen suhde on aito takaisinkytkentä.
        for (int i = 0; i < kSuhteet; ++i)
        {
            const auto& r = p.r[(size_t) i]; auto& k = teko[(size_t) i]; const bool g = portti (i);
            if (r.maara <= 0.001 || (! g && k.hiljaa())) { if (r.maara > 0.001) k.lepaa (x[r.kohde][0], x[r.kohde][1]); continue; }
            k.process (x[r.kohde][0], x[r.kohde][1], post[r.kun], g);
        }
        double mL = 0, mR = 0, dl = 0, dr = 0, kl = 0, kr = 0;
        for (int s = 0; s < kSoittajat; ++s)
        {
            const auto& q = p.s[(size_t) s]; post[s] = 0.5 * (x[s][0] + x[s][1]);
            auto& g = kM[(size_t) s]; g += 0.0015 * ((q.mute ? 0.0 : q.taso * q.taso * vg[s]) - g);
            const double pl = std::min (1.0, 1.0 - q.pan), pr = std::min (1.0, 1.0 + q.pan), l = x[s][0] * g * pl, r = x[s][1] * g * pr;
            mittari[(size_t) s] = std::max (mittari[(size_t) s] * 0.99985, std::abs (l) + std::abs (r));
            mL += l; mR += r; dl += l * q.tila; dr += r * q.tila; kl += l * q.tila; kr += r * q.tila;
        }
        if (p.leveys > 0.003) { float u = (float) mL, v = (float) mR; kuoro.process (u, v); mL = u; mR = v; }
        float a = (float) dl, b = (float) dr; viive.process (a, b);
        float c = (float) (kl + 0.35 * a * p.dTaso), d = (float) (kr + 0.35 * b * p.dTaso); sali.process (c, d);
        mL += 1.3 * p.dTaso * a + 1.5 * p.kTaso * c; mR += 1.3 * p.dTaso * b + 1.5 * p.kTaso * d;
        if (p.kirkkaus < 0.499) { tilt[0] += tiltK * (mL - tilt[0]); tilt[1] += tiltK * (mR - tilt[1]); mL = tilt[0]; mR = tilt[1]; } else { tilt[0] = mL; tilt[1] = mR; }
        const double u = 0.95 * p.ulos;
        outL = (float) sat (mL * u); outR = (float) sat (mR * u);
    }
    // läpinäkyvä alle 0,6:n, sen yli pehmeästi kohti yhtä
    static double sat (double x) { const double a = std::abs (x); if (a < 0.6) return x; return std::copysign (0.6 + 0.4 * std::tanh ((a - 0.6) / 0.4), x); }

    struct Kimmo { int n = 0; double t = 0, vali = 1000, v = 1; };
    double fs = 48000, spt = 1000, vapaa = 0, taive = 1, tilt[2] {}, tiltK = 1, post[kSoittajat] {};
    long lastTick = -999999, ika = 0; int alhaalla = 0, ctl = 0; bool isanta = false, myohassa = false;
    Param p;
    std::array<std::array<Aani, kAania>, kSoittajat> aani;
    std::array<kfx::Kohtaaminen, kSuhteet> teko;
    std::array<kseq::Suhde, kSuhteet> suhde;
    kseq::Kohtaamiset<kSuhteet> kohtaamiset;
    std::array<std::shared_ptr<const OmaSample>, kSoittajat> oma;
    std::vector<std::pair<int, double>> held; std::vector<int> sorted;
    std::array<kseq::Askel, kSoittajat> viim {}; std::array<long, kSoittajat> viimT {}; std::array<double, kSoittajat> viimHz { 220, 220, 220 }, kM {}, mittari {};
    std::array<Kimmo, kSoittajat> kimmo; std::array<int, kSuhteet> osuma {};
    kfx::Perusviive viive; kfx::Sali sali; kh::SafetyChain turva; kfx::Ensemble kuoro;
    double vx = 0, vy = 0, vg[kSoittajat] { 1, 1, 1 }; long long kello = 0;
};
} // namespace ko
