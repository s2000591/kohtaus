#pragma once
// Harmonia: miten kaistan aste muuttuu nuotiksi. Aste liikkuu joko soitetun soinnun säveliä tai asteikkoa pitkin.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ko
{
constexpr int kAsteikot = 8;
inline const char* asteikkoNimi (int i)
{
    static const char* n[kAsteikot] = { "Molli", "Duuri", "Doorinen", "Fryyginen", "Fryyginen dom.", "Harm. molli", "Mollipentatoninen", "Duuripentatoninen" };
    return n[std::clamp (i, 0, kAsteikot - 1)];
}
struct Asteikko { int n; int s[7]; };
inline const Asteikko& asteikko (int i)
{
    static const Asteikko a[kAsteikot] = { { 7, { 0, 2, 3, 5, 7, 8, 10 } }, { 7, { 0, 2, 4, 5, 7, 9, 11 } }, { 7, { 0, 2, 3, 5, 7, 9, 10 } }, { 7, { 0, 1, 3, 5, 7, 8, 10 } },
                                           { 7, { 0, 1, 4, 5, 7, 8, 10 } }, { 7, { 0, 2, 3, 5, 7, 8, 11 } }, { 5, { 0, 3, 5, 7, 10 } }, { 5, { 0, 2, 4, 7, 9 } } };
    return a[std::clamp (i, 0, kAsteikot - 1)];
}
inline int fdiv (int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// siirtää nuottia asteikkoa pitkin; asteikon ulkopuolinen nuotti säilyttää poikkeamansa
inline int asteikolla (int nuotti, int aste, int savellaji, int laji)
{
    const auto& a = asteikko (laji);
    const int rel = nuotti - savellaji, o = fdiv (rel, 12), pc = rel - 12 * o;
    int i = 0; while (i + 1 < a.n && a.s[i + 1] <= pc) ++i;
    const int poikkeama = pc - a.s[i], q = i + aste, oo = fdiv (q, a.n);
    return savellaji + 12 * (o + oo) + a.s[q - oo * a.n] + poikkeama;
}
// siirtää nuottia soinnun säveliä pitkin (oktaavit jatkuvat ylös ja alas). Yksi kosketin = kolmisointu asteikosta.
inline int soinnulla (const std::vector<int>& pohja, int nuotti, int aste, int savellaji, int laji)
{
    int c[16] {}, n = 0;
    auto lisaa = [&] (int x) { const int pc = ((x % 12) + 12) % 12; for (int i = 0; i < n; ++i) if (c[i] == pc) return; if (n < 12) c[n++] = pc; };
    for (int x : pohja) lisaa (x);
    if (n < 2) { lisaa (asteikolla (nuotti, asteikko (laji).n == 7 ? 2 : 1, savellaji, laji)); lisaa (asteikolla (nuotti, asteikko (laji).n == 7 ? 4 : 3, savellaji, laji)); }
    lisaa (nuotti);
    std::sort (c, c + n);
    const int o = fdiv (nuotti, 12), pc = nuotti - 12 * o; int i = 0; while (i < n && c[i] != pc) ++i;
    const int q = i + aste, oo = fdiv (q, n);
    return 12 * (o + oo) + c[q - oo * n];
}
inline double hz (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }
} // namespace ko
