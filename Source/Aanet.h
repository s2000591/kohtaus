#pragma once
// Äänilähteet: 15 tapaa tehdä yksi askel. Kaikilla samat kaksi säädintä, SÄVY (tumma .. kirkas) ja MUOTO (lähteen oma luonne).
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>
#include "Aaltotaulu.h"
#include "Haukku.h"
#include "Resonators.h"
#include "Supersaw.h"

namespace ko
{
enum Lahde { lAalto = 0, lSupersaha, lPulssi, lFm, lKieli, lKello, lKuoro, lHaukku, lKupla, lSyke, lMetalli, lBitti, lOma, lMatto, lLasi, lCount };   // uudet loppuun: numerot tallentuvat projekteihin
inline const char* lahdeNimi (int i)
{
    static const char* n[lCount] = { "Aalto", "Supersaha", "Pulssi", "FM", "Kieli", "Kello", "Kuoro", "Haukku", "Kupla", "Syke", "Metalli", "Bitti", "Oma", "Matto", "Lasi" };
    return n[std::clamp (i, 0, lCount - 1)];
}
inline const char* lahdeLyhyt (int i)
{
    static const char* n[lCount] = { "AAL", "SAH", "PUL", "FM", "KIE", "KEL", "KUO", "HAU", "KUP", "SYK", "MET", "BIT", "OMA", "MAT", "LAS" };
    return n[std::clamp (i, 0, lCount - 1)];
}
inline const char* muotoOhje (int i)
{
    static const char* n[lCount] = {
        "aaltopankki: analoginen, kurkku, lasi, digi, urku, myrkky", "sahojen leveys", "pulssin leveys ja huojunta", "kantoaallon ja moduloijan suhde",
        "ruoste kielessä", "materiaali: kieli, puu, kello, lasi", "vokaali: u o a e i", "koiran koko: iso .. pentu", "kuplan nousu",
        "sävelen pudotus", "metalli .. kohina", "aalto .. kohina", "aloituskohta samplessa",
        "liukuu kaikkien aaltopankkien läpi", "lasin huojunta ja harvat yläsävelet" };
    return n[std::clamp (i, 0, lCount - 1)];
}

struct OmaSample { std::vector<float> data; double rate = 48000, rootHz = 261.63; };

struct Nuotti { int lahde = 0; double hz = 220, voima = 1, savy = 0.5, muoto = 0.5, pituus = 0.1, att = 0.002, dec = 0.4, rel = 0.05, pan = 0; bool pito = false; double hai = 0, aika = 0; };   // hai > 0: ristihäivytys sekunteina, aika: yhteinen kello vaiheille

class Aani
{
public:
    void prepare (double sampleRate, uint32_t siemen)
    {
        fs = sampleRate; rnd = siemen * 2654435761u + 77; hau.prepare (fs); ks.prepare (fs, (int) (fs / 18.0) + 16); saw.reset (siemen); on = false;
    }
    bool active() const { return on; }
    bool gated() const { return on && gate > 0; }
    double level() const { return env * fade; }
    long age = 0;

    void start (const Nuotti& n, const std::shared_ptr<const OmaSample>& s)
    {
        nt = n; on = true; gate = std::max (8.0, n.pituus * fs); t = 0; env = 0; attDone = false; bend = bendT = 1; ctl = 0; click = 1; fade = 1; fadeK = 0;
        aK = 1.0 - std::exp (-1.0 / (std::max (0.0006, n.att) * 0.4 * fs));
        dK = n.pito ? 1.0 : std::exp (-1.0 / (std::max (0.008, n.dec) * fs));
        rK = std::exp (-1.0 / (std::max (0.004, n.rel) * 0.35 * fs));
        env2 = 1; e2K = std::exp (-1.0 / (std::clamp (n.dec * 0.45, 0.02, 1.2) * fs));
        s1 = s2 = hp = 0; lfoPh = rand01();
        // Ristihäivytys: sama nuotti samassa vaiheessa peräkkäisissä äänissä, joten vaihto ei kumoa ääntä.
        hx = 0; hK = n.hai > 0 ? 1.0 / std::max (32.0, n.hai * fs) : 0; const double va = n.hai > 0 ? n.aika * n.hz : 0.0;
        if (n.hai > 0) { env = 1; attDone = true; if (n.lahde != lSyke && n.lahde != lKupla && n.lahde != lMetalli) dK = 1.0; }
        switch (n.lahde)
        {
            case lAalto: osc.reset (va); osc2.reset (0.31 + va * 1.0036); break;
            case lMatto: for (int k = 0; k < 6; ++k) mo[k].reset (0.17 * (k % 3) + va * kMattoVire[k % 3]); break;
            case lLasi: for (int k = 0; k < 5; ++k) mp[k] = va * kLasi[k] - std::floor (va * kLasi[k]); break;
            case lPulssi: case lBitti: ph = 0; lfsr = 1; break;
            case lFm: ph = phm = 0; break;
            case lKieli:
            {
                ks.scale (0.12);
                const double T = n.pito ? 6.0 : std::clamp (n.dec * 3.0, 0.08, 8.0);
                ks.tuneTo (n.hz, std::pow (10.0, -3.0 / (n.hz * T)), 0.62 - 0.55 * n.savy);
                burst = (int) (fs / n.hz) + 1; nlp = 0; break;
            }
            case lKello:
            {
                const double T = n.pito ? 5.0 : std::clamp (n.dec * 3.5, 0.06, 9.0); double sum = 0;
                for (int k = 0; k < kMoodit; ++k)
                {
                    double r = kfx::modeRatio (n.muoto * 3.0, k); if (n.muoto > 0.4 && n.muoto < 0.85) r *= 1.0;
                    const double f = n.hz * r, a = f < fs * 0.42 ? std::pow (k + 1.0, -1.7 + 1.35 * n.savy) : 0.0;
                    const double d = std::exp (-6.9 / (T / (1.0 + 0.35 * (r - 1.0)) * fs)), w = 2 * kPi * f / fs;
                    mc[k] = d * std::cos (w); ms[k] = d * std::sin (w); mr[k] = 0; mi[k] = a; sum += a;
                }
                for (auto& m : mi) m *= 0.75 / std::max (0.6, sum);
                break;
            }
            case lKuoro: ph = rand01(); phm = rand01(); for (auto& f : fo) f = {}; break;
            case lHaukku: hau.set (n.muoto, 0.10 + 0.5 * std::max (0.0, n.voima - 0.75), n.savy, 0.86); hau.trigger (n.hz, std::clamp (std::max (n.pituus * 1.15, 0.13), 0.13, 0.9), n.voima); break;
            case lKupla: case lSyke: ph = 0; break;
            case lMetalli: for (int k = 0; k < 6; ++k) mp[k] = rand01(); break;
            case lOma: smp = s; pos = smp ? n.muoto * 0.8 * (double) smp->data.size() : 0; break;
            default: break;
        }
    }
    void release() { gate = std::min (gate, 0.0); }
    bool haivyy() const { return hK > 0; }
    void steal() { fadeK = 1.0 / (0.004 * fs); }
    void setBend (double ratio) { bendT = ratio; }

    double tick()
    {
        if (! on) return 0.0;
        if (--ctl < 0) { ctl = 15; bend += 0.22 * (bendT - bend); control(); }
        // verho
        if (hK > 0)
        {
            if (gate > 0) { gate -= 1.0; hx = std::min (1.0, hx + hK); if (nt.lahde == lSyke || nt.lahde == lKupla || nt.lahde == lMetalli) env *= dK; }
            else { hx -= hK; if (hx <= 0) { on = false; return 0; } }
        }
        else if (gate > 0)
        {
            gate -= 1.0;
            if (! attDone) { env += aK * (1.05 - env); if (env >= 1.0) { env = 1; attDone = true; } }
            else env *= dK;
        }
        else { env *= rK; if (env < 1.0e-4) { on = false; return 0; } }
        env2 *= e2K;
        if (fadeK > 0) { fade -= fadeK; if (fade <= 0) { on = false; return 0; } }
        double y = 0; const double inc = hz / fs;
        switch (nt.lahde)
        {
            case lAalto: y = 0.95 * (osc.tick (inc) + 0.7 * osc2.tick (inc * 1.0036)); break;
            case lSupersaha: y = lp (0.62 * saw.tick (inc)); break;
            case lPulssi:
            {
                ph += inc; if (ph >= 1) ph -= 1; double p2 = ph + pw; if (p2 >= 1) p2 -= 1;
                y = (2 * ph - 1 - blep (ph, inc)) - (2 * p2 - 1 - blep (p2, inc)); y = lp (0.42 * y); break;
            }
            case lFm:
            {
                phm += inc * ratio; phm -= std::floor (phm); ph += inc; if (ph >= 1) ph -= 1;
                fb = 0.5 * fb + 0.5 * sn (phm + 0.05 * fb * nt.savy); y = 0.72 * sn (ph + idx * fb); break;
            }
            case lKieli:
            {
                double x = 0;
                if (burst > 0) { --burst; nlp += (0.12 + 0.8 * nt.savy) * (noise() - nlp); x = nlp * (0.6 + 0.5 * (1 - nt.savy)); }
                y = 1.15 * ks.tick (x, nt.muoto > 0.25 ? (nt.muoto - 0.25) * 0.9 : 0.0); break;
            }
            case lKello:
                for (int k = 0; k < kMoodit; ++k) { const double a = mr[k] * mc[k] - mi[k] * ms[k]; mi[k] = mr[k] * ms[k] + mi[k] * mc[k]; mr[k] = a; y += a; }
                y *= 1.25; break;
            case lKuoro:
            {
                ph += inc * vib; if (ph >= 1) ph -= 1; phm += inc * 1.0055 / vib; if (phm >= 1) phm -= 1;
                const double x = 0.5 * ((2 * ph - 1 - blep (ph, inc)) + (2 * phm - 1 - blep (phm, inc))) + 0.05 * noise();
                for (int k = 0; k < 3; ++k) y += fg[k] * fo[k].tick (x);
                y = 0.9 * y + 0.05 * x; break;
            }
            case lHaukku: y = 0.95 * hau.tick(); if (! hau.active()) { on = false; } break;
            case lKupla:
            {
                const double tt = t / fs, k = 1.0 + (0.2 + 2.6 * nt.muoto) * std::min (3.0, tt * 9.0);
                ph += inc * k; ph -= std::floor (ph); const double s = sn (ph); y = 0.72 * (s + nt.savy * 0.5 * sn (2 * ph + 0.12 * s)); break;
            }
            case lSyke:
            {
                const double dr = nt.muoto * 7.0 * std::exp (-t / (0.018 * fs)) + nt.muoto * 1.2 * std::exp (-t / (0.07 * fs));
                ph += inc * (1 + dr); ph -= std::floor (ph); const double g = 1.0 + 5.0 * nt.savy;
                y = 0.8 * std::tanh (g * sn (ph + 0.25 * std::exp (-t / (0.002 * fs)) * nt.savy)) / std::tanh (std::min (g, 2.2)); break;
            }
            case lMetalli:
            {
                static const double R[6] = { 1.0, 1.342, 1.2312, 1.6532, 1.9523, 2.1523 };
                double x = 0; for (int k = 0; k < 6; ++k) { mp[k] += mb * R[k]; if (mp[k] >= 1) mp[k] -= 1; x += mp[k] < 0.5 ? 1.0 : -1.0; }
                x = x / 6.0 * (1 - nt.muoto) * 1.6 + noise() * nt.muoto * 0.8;
                y = bp (x) * 1.5; break;
            }
            case lBitti:
            {
                acc += srate; if (acc >= 1) { acc -= std::floor (acc); ph += inc / srate; if (ph >= 1) { ph -= std::floor (ph); const unsigned b = (lfsr ^ (lfsr >> 6)) & 1u; lfsr = (lfsr >> 1) | (b << 14); nz = (lfsr & 1u) ? 1 : -1; if (lfsr == 0) lfsr = 1; }
                    const double tri = ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph, pu = ph < 0.25 ? 1.0 : -0.6;
                    const double m = nt.muoto * 2; const double w = m < 1 ? tri * (1 - m) + pu * m : pu * (2 - m) + nz * (m - 1); hold = std::round (w * 7.0) / 7.0; }
                y = 0.55 * hold; break;
            }
            case lOma:
            {
                if (! smp || smp->data.size() < 4) { on = false; break; }
                const size_t i = (size_t) pos; if (i + 2 >= smp->data.size()) { on = false; break; }
                const double f = pos - (double) i; const float* d = smp->data.data() + i; const double ym = i > 0 ? d[-1] : d[0];
                const double c1 = 0.5 * (d[1] - ym), c2 = ym - 2.5 * d[0] + 2 * d[1] - 0.5 * d[2], c3 = 0.5 * (d[2] - ym) + 1.5 * (d[0] - d[1]);
                y = lp (0.8 * (((c3 * f + c2) * f + c1) * f + d[0])); pos += inc * fs / smp->rootHz * smp->rate / fs; break;
            }
            case lMatto:
            {
                // liukuva kerros kahden aaltopankin välillä, kolme hieman eri vireistä kopiota
                double a = 0, b = 0; for (int k = 0; k < 3; ++k) { a += mo[k].tick (inc * kMattoVire[k]); b += mo[k + 3].tick (inc * kMattoVire[k]); }
                y = lp (0.62 * (a * (1 - mix) + b * mix)); break;
            }
            case lLasi:
            {
                for (int k = 0; k < 5; ++k) { mp[k] += inc * kLasi[k]; if (mp[k] >= 1) mp[k] -= 1; y += fgL[k] * sn (mp[k]); } y *= 0.75 / std::max (0.8, juuri * 0.8); break;
            }
            default: break;
        }
        t += 1;
        // tasot mitattu (tests/MoottoriTest.cpp): lähteet ovat keskenään suunnilleen yhtä voimakkaita
        static const double G[lCount] = { 1.15, 0.80, 1.0, 0.78, 1.45, 1.45, 1.0, 1.5, 0.8, 0.85, 0.62, 0.9, 1.0, 1.0, 1.0 };
        return y * G[nt.lahde] * env * (hK > 0 ? std::pow (hx, 0.7) : 1.0) * fade * (0.30 + 0.70 * nt.voima);
    }
    double pan() const { return nt.pan; }

private:
    static constexpr double kPi = 3.14159265358979323846;
    static constexpr int kMoodit = 12;
    static constexpr double kMattoVire[3] = { 1.0, 0.9958, 1.0041 }, kLasi[5] = { 1.0, 2.0, 3.0, 5.0, 8.0 };
    static double sn (double p) { return std::sin (2 * kPi * p); }
    static double blep (double p, double i) { if (p < i) { p /= i; return p + p - p * p - 1; } if (p > 1 - i) { p = (p - 1) / i; return p * p + p + p + 1; } return 0; }
    double noise() { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return rnd * (2.0 / 4294967296.0) - 1.0; }
    double rand01() { return 0.5 + 0.5 * noise(); }
    double lp (double x) { const double v1 = a1 * (s1 + g * (x - s2)), v2 = s2 + g * v1; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; return v2; }
    double bp (double x) { const double v1 = a1 * (s1 + g * (x - s2)), v2 = s2 + g * v1; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; hp = x - kq * v1 - v2; return 0.75 * hp + 0.35 * v1; }
    void cutoff (double f, double q) { g = std::tan (kPi * std::clamp (f, 30.0, fs * 0.42) / fs); kq = 1 / q; a1 = 1 / (1 + g * (g + kq)); }
    struct Fo { double g = 0, k = 1, a = 0, s1 = 0, s2 = 0; void set (double f, double q, double fs) { g = std::tan (kPi * std::min (f, 0.42 * fs) / fs); k = 1 / q; a = 1 / (1 + g * (g + k)); }
        double tick (double x) { const double v1 = a * (s1 + g * (x - s2)), v2 = s2 + g * v1; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; return k * v1; } };
    void control()
    {
        hz = std::clamp (nt.hz * bend, 12.0, fs * 0.45);
        lfoPh += 16.0 / fs; const double T = t / fs;
        const double cf = 90.0 * std::pow (2.0, 7.3 * nt.savy) * std::pow (hz / 220.0, 0.4) * (1.0 + 2.2 * env2);
        switch (nt.lahde)
        {
            case lAalto: { const int b = std::min (5, (int) (nt.muoto * 5.999)); const double f = std::clamp (nt.savy * (0.55 + 0.6 * env2) + 0.04 * std::sin (2 * kPi * 0.31 * lfoPh), 0.0, 1.0); osc.set (b, f); osc2.set (b, f); break; }
            case lSupersaha: saw.set (0.12 + 0.36 * nt.muoto, 0.25 + 0.6 * nt.muoto); cutoff (cf, 1.1); break;
            case lPulssi: pw = std::clamp (0.5 - 0.40 * nt.muoto + (0.05 + 0.25 * (nt.muoto < 0.5 ? nt.muoto : 1 - nt.muoto)) * std::sin (2 * kPi * 0.8 * lfoPh), 0.04, 0.96); cutoff (cf, 1.0); break;
            case lFm: { static const double R[8] = { 0.5, 1, 2, 3, 1.414, 3.53, 5, 7.07 }; ratio = R[std::min (7, (int) (nt.muoto * 7.999))]; idx = (0.05 + 1.15 * nt.savy * nt.savy) * (0.25 + 0.75 * env2) * std::min (1.0, 900.0 / hz + 0.15); break; }
            case lKieli: break;
            case lKuoro:
            {
                vib = 1.0 + 0.004 * std::min (1.0, T * 2) * std::sin (2 * kPi * 5.1 * lfoPh);
                static const double F[5][3] = { { 320, 750, 2300 }, { 460, 830, 2500 }, { 720, 1180, 2600 }, { 480, 1850, 2650 }, { 290, 2250, 3000 } };
                const double p = nt.muoto * 4; const int i = std::min (3, (int) p); const double m = p - i; static const double G[3] = { 2.2, 1.5, 0.9 };
                for (int k = 0; k < 3; ++k) { fo[k].set (F[i][k] * (1 - m) + F[i + 1][k] * m, 6.0 + 2 * k, fs); fg[k] = G[k] * (k == 0 ? 1.0 : 0.15 + 1.1 * nt.savy); }
                break;
            }
            case lHaukku: hau.setPitch (hz); break;
            case lMetalli: mb = std::min (0.2, 330.0 * std::pow (hz / 261.6, 0.35) / fs); cutoff (1800.0 * std::pow (2.0, 2.6 * nt.savy), 0.9); break;
            case lBitti: srate = std::min (1.0, (1500.0 * std::pow (2.0, 5.0 * nt.savy)) / fs); break;
            case lMatto:
            {
                const double x = nt.muoto * (kfx::Aaltopankki::kPankit - 1); const int b = std::min (kfx::Aaltopankki::kPankit - 2, (int) x); mix = x - b;
                const double f = std::clamp (0.15 + 0.6 * nt.savy + 0.08 * std::sin (2 * kPi * 0.13 * lfoPh), 0.0, 1.0); for (int k = 0; k < 3; ++k) { mo[k].set (b, f); mo[k + 3].set (b + 1, f); }
                cutoff (300.0 * std::pow (2.0, 5.2 * nt.savy) * std::pow (hz / 220.0, 0.4), 0.72); break;
            }
            case lLasi:
            {
                double sum = 0; for (int k = 0; k < 5; ++k) { const double h = (1.0 - nt.muoto * 0.65 * (0.5 + 0.5 * std::sin (2 * kPi * (0.23 + 0.17 * k) * lfoPh + 1.3 * k))) * std::pow (kLasi[k], -2.1 + 1.7 * nt.savy) * (hz * kLasi[k] < 9000 ? 1.0 : 0.0); fgL[k] += (T < 0.002 ? 1.0 : 0.02) * (h - fgL[k]); sum += h; }
                juuri = sum; break;
            }
            case lOma: cutoff (400.0 * std::pow (2.0, 5.6 * nt.savy), 0.75); break;
            default: break;
        }
    }

    double fs = 48000, env = 0, env2 = 1, aK = 1, dK = 1, rK = 0.99, e2K = 1, gate = 0, t = 0, hz = 220, bend = 1, bendT = 1, fade = 1, fadeK = 0, click = 0;
    bool on = false, attDone = false;
    int ctl = 0; uint32_t rnd = 1;
    Nuotti nt;
    kfx::AaltoOsk osc, osc2; kfx::Supersaw saw; kfx::KsString ks; kfx::Haukku hau;
    double ph = 0, phm = 0, pw = 0.5, ratio = 1, idx = 1, fb = 0, nlp = 0, vib = 1, lfoPh = 0, mb = 0.01, srate = 1, acc = 0, hold = 0, nz = 1, pos = 0;
    int burst = 0; unsigned lfsr = 1;
    double mc[kMoodit] {}, ms[kMoodit] {}, mr[kMoodit] {}, mi[kMoodit] {}, mp[6] {}, fg[3] {};
    Fo fo[3];
    double g = 0.1, kq = 1, a1 = 0.5, s1 = 0, s2 = 0, hp = 0;
    kfx::AaltoOsk mo[6]; double mix = 0, fgL[5] {}, juuri = 1, hx = 0, hK = 0;
    std::shared_ptr<const OmaSample> smp;
};
} // namespace ko
