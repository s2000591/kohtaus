// Moottorin testit ilman JUCEa, ja demot: MoottoriTest [kansio]
#include "Oletukset.h"
#include "Efektit.h"
#include "Presetit.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <complex>
#include <functional>
using namespace ko; static const double fs = 48000; static int fails = 0;
static void check (bool ok, const std::string& w) { if (! ok || w[0] != ' ') std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w.c_str()); if (! ok) ++fails; }
struct Aanite { std::vector<float> l, r; double kuorma = 0; };
struct Sointu { double alku; std::vector<int> n; };
static void aseta (Moottori& m, const Arvot& a, const Tilat& k) { Param p; lueParam ([&] (size_t i, const std::vector<std::string>& id) { return a.at (id[i]); }, p, m.kaistat); asetaTilat (m.kaistat, k, p.morfaus); m.set (p); const auto t = efektit (a); m.fx.rakenna (t); m.fx.aseta (t); }
static Aanite soita (const Arvot& a, const Tilat& k, double tahtia, double bpm, const std::vector<Sointu>& ch, double alku = 0, int blk = 256, double hanta = 1.5, std::function<void (double, Arvot&)> autom = {})
{
    auto m = std::make_unique<Moottori>(); m->fx.rakenna (efektit (a)); m->prepare (fs); Arvot b = a; aseta (*m, b, k); const double beats = tahtia * 4; const size_t N = (size_t) ((beats * 60 / bpm + hanta) * fs); Aanite o; o.l.resize (N); o.r.resize (N);
    size_t c = 0; std::vector<int> nyt; const auto t0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < N; i += (size_t) blk)
    {
        const double pos = i / fs * bpm / 60; if (autom) { autom (pos / beats, b); aseta (*m, b, k); }
        if (c < ch.size() && pos >= ch[c].alku) { for (int n : nyt) m->noteOff (n); nyt = ch[c].n; for (int n : nyt) m->noteOn (n, .85); ++c; }
        if (pos >= beats && ! nyt.empty()) { for (int n : nyt) m->noteOff (n); nyt.clear(); }
        m->process (&o.l[i], &o.r[i], (int) std::min ((size_t) blk, N - i), bpm, true, alku + pos);
    }
    o.kuorma = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (N / fs); return o;
}
static double rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * (double) x[i]; return std::sqrt (s / (double) (b - a)); }
static double db (double x) { return 20 * std::log10 (std::max (1e-9, x)); }
static void wav (const std::string& f, const Aanite& a)
{
    FILE* h = std::fopen (f.c_str(), "wb"); if (! h) return; const uint32_t n = (uint32_t) a.l.size() * 4, r = 48000, br = r * 4, sz = 36 + n, sb = 16; const uint16_t fm = 1, ch = 2, al = 4, bi = 16;
    std::fwrite ("RIFF", 1, 4, h); std::fwrite (&sz, 4, 1, h); std::fwrite ("WAVEfmt ", 1, 8, h); std::fwrite (&sb, 4, 1, h); std::fwrite (&fm, 2, 1, h); std::fwrite (&ch, 2, 1, h); std::fwrite (&r, 4, 1, h); std::fwrite (&br, 4, 1, h); std::fwrite (&al, 2, 1, h); std::fwrite (&bi, 2, 1, h); std::fwrite ("data", 1, 4, h); std::fwrite (&n, 4, 1, h);
    for (size_t i = 0; i < a.l.size(); ++i) { int16_t s[2] = { (int16_t) (a.l[i] * 32000), (int16_t) (a.r[i] * 32000) }; std::fwrite (s, 2, 2, h); } std::fclose (h);
}
int main (int argc, char** argv)
{
    std::printf ("Lähteet (huippu / tehollisarvo, vire)\n");
    for (int l = 0; l < lCount; ++l) if (l != lOma)
    {
        double pk = 0, e = 0; int c = 0; double worst = 0;
        for (int note : { 45, 57, 69 }) for (double mu : { 0.0, 0.5, 1.0 })
        {
            Aani a; a.prepare (fs, 3); Nuotti n; n.lahde = l; n.hz = hz (note); n.muoto = mu; n.savy = .5; n.dec = .5; n.pituus = .4; a.start (n, nullptr); std::vector<double> y (19200); for (auto& v : y) { v = a.tick(); pk = std::max (pk, std::abs (v)); e += v * v; ++c; check (std::isfinite (v), " nan"); }
            const bool savelinen = l != lMetalli && l != lKupla && ! (l == lBitti && mu > .6) && ! (l == lSyke) && ! (l == lKello) && ! (l == lFm && (mu == 0 || mu == .5));
            if (savelinen) { double bf = 0, ba = 0; for (double f = n.hz * .94; f < n.hz * 1.06; f *= 1.0006) { std::complex<double> s = 0; for (size_t i = 3000; i < 15000; ++i) s += y[i] * (0.5 - 0.5 * std::cos (2 * M_PI * (i - 3000) / 12000.0)) * std::polar (1.0, -2 * M_PI * f * i / fs); if (std::abs (s) > ba) { ba = std::abs (s); bf = f; } } worst = std::max (worst, std::abs (1200 * std::log2 (bf / n.hz))); }
        }
        std::printf ("   %-10s %.2f / %5.1f dB   %4.1f senttiä\n", lahdeNimi (l), pk, db (std::sqrt (e / c)), worst); check (pk < 1.6 && worst < (l == lSupersaha ? 40 : 22),   /* supersahan sivusahat voivat olla keskisahaa voimakkaampia */ " lähde");
    }
    std::printf ("Harmonia\n"); check (asteikolla (60, 2, 0, 0) == 63 && asteikolla (60, -1, 0, 0) == 58 && asteikolla (61, 7, 0, 0) == 73, "asteikko"); check (soinnulla ({ 57, 60, 64 }, 57, 3, 0, 0) == 69 && soinnulla ({ 57, 60, 64 }, 57, -1, 0, 0) == 52, "sointu"); check (soinnulla ({ 60 }, 60, 1, 0, 1) == 64 && soinnulla ({ 60 }, 60, 2, 0, 0) == 67, "yhdestä koskettimesta kolmisointu");
    for (int i = 0; i < 200; ++i) { Kuvio k; arvo (k, {}, (uint32_t) i + 1); const auto t = kirjoita (k); if (kirjoita (lue (t)) != t) { check (false, "kuvion tallennus"); break; } if (i == 199) check (true, "kuvion tallennus"); }
    for (auto& p : presetit()) { const auto t = lueTilat (p.kuvio); check (kirjoita (lueTilat (kirjoita (t))) == kirjoita (t), " tilojen tallennus"); }

    const std::vector<Sointu> am { { 0, { 45, 57, 60, 64 } }, { 16, { 41, 57, 60, 65 } } };
    std::printf ("Presetit (120 bpm)\n");
    for (auto& p : presetit())
    {
        auto a = oletukset(); lisaaTeksti (a, p.arvot); for (auto& x : a) { bool on = false; for (auto& d : maaritykset()) on = on || (d.id == x.first && x.second >= d.lo && x.second <= d.hi); on = on || vanhaEfektiavain (x.first); check (on, " tuntematon arvo " + x.first); }
        const auto o = soita (a, lueTilat (p.kuvio), 8, 120, am); float pk = 0; double dif = 0, tot = 1e-12; bool fin = true; for (size_t i = 0; i < o.l.size(); ++i) { pk = std::max (pk, std::max (std::abs (o.l[i]), std::abs (o.r[i]))); fin = fin && std::isfinite (o.l[i]); dif += std::pow (o.l[i] - o.r[i], 2); tot += std::pow (o.l[i], 2) + std::pow (o.r[i], 2); }
        std::printf ("   %-18s huippu %.2f  %6.1f dB  leveys %.2f  kuorma %4.1f %%\n", p.nimi, pk, db (rms (o.l, 0, (size_t) (16 * fs))), dif / tot, 100 * o.kuorma); check (fin && pk > .1 && pk < .9, " taso");
    }
    {
        std::printf ("Toistettavuus\n"); auto a = oletukset(); lisaaTeksti (a, presetit()[0].arvot); a["m_vil"] = .8; a["m_tih"] = .7; a["mem"] = .6; a["cycle"] = 2; a["rlv"] = a["dlv"] = 0; auto k = lueTilat (presetit()[0].kuvio); const std::vector<Sointu> s { { 0, { 45, 57, 60, 64 } } };
        // nuottien alut ja sävelet ovat samat jaksosta toiseen: verrataan verhoja 20 ms:n ikkunoissa
        const auto o = soita (a, k, 12, 120, s); double d = 0, t = 0; const size_t W = 960, J = (size_t) (8 * fs); for (size_t i = J; i + W < 2 * J; i += W) { const double x = rms (o.l, i, i + W), y = rms (o.l, i + J, i + J + W); d += std::abs (x - y); t += x; } std::printf ("   jaksojen verhot eroavat %.1f %%\n", 100 * d / t); check (d / t < .12, "sama kohta kuulostaa samalta");
        const auto q = soita (a, k, 4, 120, s, 0, 64), w = soita (a, k, 4, 120, s, 0, 1024); d = t = 0; for (size_t i = 0; i + W < 8 * 48000; i += W) { const double x = rms (q.l, i, i + W); d += std::abs (x - rms (w.l, i, i + W)); t += x; } check (d / t < .05, "lohkokoko ei vaikuta");
    }
    {
        std::printf ("Kohtaamiset muuttavat ääntä\n"); auto a = oletukset(); lisaaTeksti (a, presetit()[0].arvot); a["rlv"] = a["dlv"] = 0; a["p1_mut"] = a["p2_mut"] = 1; a["r1_maa"] = a["r2_maa"] = a["r3_maa"] = 0; auto k = lueTilat (presetit()[0].kuvio); const std::vector<Sointu> s { { 0, { 45, 57, 60, 64 } } }; const auto p = soita (a, k, 4, 120, s);
        for (int v = 0; v < 10; ++v) { a["r1_tek"] = v; a["r1_maa"] = .8; const auto o = soita (a, k, 4, 120, s); double d = 0, t = 0; for (size_t i = 0; i < 8 * 48000; ++i) { d += std::pow (o.l[i] - p.l[i], 2); t += std::pow (p.l[i], 2); } std::printf ("   %-9s ero %5.1f dB, taso %+.1f dB\n", kfx::Kohtaaminen::name (v), 10 * std::log10 (d / t + 1e-9), db (rms (o.l, 0, 384000) / rms (p.l, 0, 384000))); check (d / t > .01, " teko kuuluu"); }
    }
    {
        std::printf ("Arvonta ja makrojen ääripäät\n"); double top = 0, lo = 1, kuor = 0; int hilj = 0; for (int i = 0; i < 90; ++i) { Kuvio k; auto a = oletukset(); for (auto& m : arvo (k, {}, (uint32_t) i * 77 + 5, i >= 60)) a[m.first] = m.second; if (i % 3 == 1) for (auto n : { "m_tih", "m_vai", "m_koh", "m_sul", "m_vil", "m_kir", "mem" }) a[n] = 1; if (i % 3 == 2) for (auto n : { "m_tih", "m_vai", "m_koh", "m_sul", "m_kir" }) a[n] = 0; a.fx = arvoEfektit ((uint32_t) i * 31 + 7, i >= 60).teksti(); Tilat ti; ti.k[0] = k; ti.n = 2; ti.k[1] = muunnelma (k, (uint32_t) i + 3); a["m_mor"] = (i % 5) / 4.0; const auto o = soita (a, ti, 2, 130, am); double pk = 0; for (float x : o.l) { pk = std::max (pk, (double) std::abs (x)); if (! std::isfinite (x)) pk = 99; } const double e = rms (o.l, 0, 170000); top = std::max (top, pk); lo = std::min (lo, e); hilj += e < .012; kuor = std::max (kuor, o.kuorma); }
        std::printf ("   huippu %.2f, hiljaisin %.1f dB, hiljaisia %d, kuorma enintään %.1f %%\n", top, db (lo), hilj, 100 * kuor); check (top < .9, "ei leikkaudu"); check (hilj <= 3, "arvonta soi");
    }
    {
        // ristihäivytys: sama ääni askeleesta toiseen soi tasaisesti, vaikka nuotti alkaa joka askeleella uudestaan
        std::printf ("Häivytys\n"); auto k = lueTilat ("xxxxxxxx;0;-;0;4|.;0;-;0;2|.;0;-;0;2|1"); for (int l : { (int) lAalto, (int) lMatto, (int) lLasi }) for (double h : { 0.3, 1.0 })
        {
            auto a = oletukset(); a["p1_src"] = l; a["p1_hai"] = h; a["p1_dec"] = 1; a["p1_div"] = 4; a["p1_soi"] = 2; a["r1_maa"] = a["r2_maa"] = a["dlv"] = a["rlv"] = 0; const auto o = soita (a, k, 4, 120, { { 0, { 57 } } });
// vertailu: yksi pitkä nuotti samoilla oskillaattoreilla (oma huojunta mukana)
            const auto q = soita (a, lueTilat ("x...............;0;-;0;4|.;0;-;0;2|.;0;-;0;2|1"), 4, 120, { { 0, { 57 } } }); double worst = 0; for (size_t i = 24000; i < 7 * 48000; i += 2400) worst = std::max (worst, std::abs (db (rms (o.l, i, i + 2400) / rms (q.l, i, i + 2400)))); std::printf ("   %-6s häivytys %.1f: ero pitkään nuottiin enintään %.1f dB\n", lahdeNimi (l), h, worst); check (worst < 3.5, " tasainen");
        }
        double g[3]; vektoriTasot (-.87, .5, 1, g); check (g[0] > 1.4 && g[1] < .05 && g[2] < .05, "vektorin kulmassa soi yksi"); vektoriTasot (0, 0, 1, g); check (std::abs (g[0] - 1) < 1e-6 && std::abs (g[2] - 1) < 1e-6, "vektorin keskellä kaikki");
    }
    {
        auto a = oletukset(); lisaaTeksti (a, presetit()[0].arvot); const auto o = soita (a, lueTilat (presetit()[0].kuvio), 2, 120, { { 0, { 45, 57, 60 } } }, 0, 256, 12); check (rms (o.l, o.l.size() - 48000, o.l.size()) < 1e-4, "hiljenee, kun koskettimet nostetaan");
    }
    if (argc > 1)
    {
        const std::string d = std::string (argv[1]) + "/"; int n = 0; for (auto& p : presetit()) { auto a = oletukset(); lisaaTeksti (a, p.arvot); const double bpm = (n == 4 || n == 10 || n == 7 || n >= 14) ? 96 : n == 2 || n == 9 ? 140 : 122; char b[16]; std::snprintf (b, 16, "%02d ", ++n); wav (d + b + p.nimi + ".wav", soita (a, lueTilat (p.kuvio), 8, bpm, am, 0, 256, 4)); }
        {
            const auto& q = presetit()[20]; auto b = oletukset(); lisaaTeksti (b, q.arvot); wav (d + "21b Muodonmuuttaja, modulaatiopyora.wav", soita (b, lueTilat (q.kuvio), 20, 126, { { 0, { 45, 57, 60, 64 } }, { 16, { 41, 57, 60, 65 } }, { 32, { 45, 57, 60, 64 } }, { 48, { 43, 55, 59, 62 } }, { 64, { 45, 57, 60, 64 } } }, 0, 256, 4, [] (double t, Arvot& x) { x["m_mor"] = t < .7 ? std::clamp ((t - .04) / .62, 0.0, 1.0) : std::clamp ((.95 - t) / .2, 0.0, 1.0); }));
            for (int w : { 2, 11 }) { const auto& z = presetit()[(size_t) w]; auto c = oletukset(); lisaaTeksti (c, z.arvot); wav (d + (w == 2 ? "03b Kuutamogoa" : "12b Koirakuoro") + std::string (", morfaus.wav"), soita (c, lueTilat (z.kuvio), 12, w == 2 ? 140 : 122, { { 0, { 45, 57, 60, 64 } }, { 16, { 41, 57, 60, 65 } }, { 32, { 45, 57, 60, 64 } } }, 0, 256, 4, [] (double t, Arvot& x) { x["m_mor"] = std::clamp ((t - .1) / .7, 0.0, 1.0); })); }
        }
        auto a = oletukset(); lisaaTeksti (a, presetit()[0].arvot); wav (d + "00 Makrot liikkeessa.wav", soita (a, lueTilat (presetit()[0].kuvio), 24, 122, { { 0, { 45, 57, 60, 64 } }, { 16, { 41, 57, 60, 65 } }, { 32, { 48, 55, 60, 64 } }, { 48, { 43, 55, 59, 62 } }, { 64, { 45, 57, 60, 64 } }, { 80, { 41, 57, 60, 65 } } }, 0, 256, 5, [] (double t, Arvot& q)
        { auto r = [&] (double x, double y) { return std::clamp ((t - x) / (y - x), 0.0, 1.0); }; q["m_koh"] = r (0.04, .33); q["m_tih"] = .3 + .2 * r (0, .15) + .3 * r (.35, .55) - .3 * r (.7, .8); q["m_vil"] = .7 * r (.45, .65) * (1 - r (.72, .85)); q["m_sul"] = .1 + .85 * r (.68, .95); q["m_kir"] = .4 + .25 * r (.3, .6) - .2 * r (.8, 1); }));
    }
    std::printf (fails ? "%d VIRHETTÄ\n" : "Kaikki ok\n", fails); return fails != 0;
}
