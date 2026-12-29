#pragma once
// Tehdaspresetit. Arvot, joita ei mainita, ovat oletuksia (Parametrit.h). Kuvion merkinnät: Kuviot.h.
#include <vector>
namespace ko
{
struct Preset { const char* nimi; const char* kuvio; const char* arvot; };
inline const std::vector<Preset>& presetit()
{
    // lähteet: 0 Aalto 1 Supersaha 2 Pulssi 3 FM 4 Kieli 5 Kello 6 Kuoro 7 Haukku 8 Kupla 9 Syke 10 Metalli 11 Bitti 12 Oma 13 Matto 14 Lasi
    // jaot: 0 1/32, 1 1/16T, 2 1/16, 3 1/8T, 4 1/8, 5 1/8., 6 1/4, 7 1/2 · teot: 0 murisee 1 puhuu 2 jäätyy 3 väistää 4 tarttuu 5 soi 6 taittuu 7 kaikuu 8 murenee 9 kimpoaa
    static const std::vector<Preset> p = {
        { "Vahtikoira", "X.x.x.X.x.x-x.x.;0 0 0 3 0 0 2 0;-;0 1 0 2;1|x..x.x.;0 2 1 3 4;-;0 2 -1;2 1|X....x...;0 0 2;-;0;3|11",
          "p1_src=2 p1_okt=-1 p1_sav=.38 p1_muo=.35 p1_dec=.45 p1_soi=2 p1_til=.04 p2_src=5 p2_okt=1 p2_sav=.45 p2_muo=.75 p2_dec=.55 p2_soi=1 p2_lvl=.66 p2_til=.4 p2_pan=-.3 p3_src=7 p3_muo=.35 p3_sav=.6 p3_div=4 p3_dec=.8 p3_soi=3 p3_til=.35 p3_pan=.2 r1_kun=0 r1_koh=2 r1_tek=0 r1_maa=.6 r2_kun=1 r2_koh=2 r2_tek=2 r2_maa=.75 r3_kun=2 r3_koh=1 r3_tek=3 r3_maa=.5 gain=0.76" },
        { "Letkajenkka", "X..x..X.;0 0 3 0;-;0;1|x.xx.;0 1 2 1 3 2;- - 3 - 8;0 1 2 0;1 2|x......X....;0 3;-;0;2|21",
          "p1_src=4 p1_okt=-1 p1_sav=.5 p1_dec=.5 p1_soi=2 p2_src=4 p2_sav=.7 p2_dec=.45 p2_soi=1 p2_okt=1 p2_lvl=.7 p2_til=.25 p3_src=7 p3_muo=.95 p3_sav=.85 p3_soi=3 p3_lvl=.6 p3_til=.3 p3_pan=.35 r1_kun=1 r1_koh=2 r1_tek=9 r1_maa=.4 r2_kun=2 r2_koh=1 r2_tek=5 r2_maa=.6 r3_maa=0 scale=1 swing=.45 gain=0.69" },
        { "Kuutamogoa", ".xxX.xxx.xxX.xxx;0 0 0 0 0 0 3 0;-;0 1 0 2 1;1|x.x.xx.x.;0 1 2 4 3 1 2;-;0 1 2 3 2 1 0;1 1 2|x.......x..;0 2 1;-;0 2;4|4",
          "p1_src=2 p1_okt=-1 p1_sav=.34 p1_muo=.1 p1_dec=.36 p1_soi=2 p1_til=0 p2_src=3 p2_muo=.2 p2_sav=.55 p2_dec=.42 p2_soi=1 p2_til=.45 p2_okt=1 p2_lvl=.62 p3_src=0 p3_muo=.95 p3_sav=.5 p3_div=4 p3_dec=.8 p3_soi=3 p3_lvl=.6 p3_til=.5 r1_kun=0 r1_koh=1 r1_tek=0 r1_maa=.3 r2_kun=1 r2_koh=2 r2_tek=6 r2_maa=.6 r3_kun=2 r3_koh=1 r3_tek=4 r3_maa=.7 scale=4 walk=1 dlv=.4 m_vai=.62 gain=0.74" },
        { "Aaltojono", "Xxxxxxxx;0 0 1 0 2 0 1 3;0 3 8 5 0 14 4 6;0 1 -1 1 0;2;0 2 -2 1 4|x..x.;0 2 3;-;0;3|X......;0;-;0;4|7",
          "p1_src=0 p1_sav=.4 p1_muo=.3 p1_dec=.6 p1_soi=0 p1_til=.3 p1_lvl=.74 p2_src=9 p2_okt=-2 p2_muo=.4 p2_sav=.2 p2_dec=.5 p2_soi=2 p2_til=0 p2_div=4 p3_src=6 p3_muo=.5 p3_sav=.4 p3_div=6 p3_dec=.95 p3_att=.4 p3_soi=0 p3_lvl=.5 p3_til=.6 r1_kun=1 r1_koh=0 r1_tek=3 r1_maa=.55 r2_kun=0 r2_koh=2 r2_tek=1 r2_maa=.7 r3_kun=2 r3_koh=0 r3_tek=5 r3_maa=.3 m_sul=.3 gain=0.53" },
        { "Pakkasyö", "X.....x....;0 2 1;-;0 1;3|x...x..;0 2 4 3 5;-;0 1 2;2|x............;0;-;0;4|33",
          "p1_src=5 p1_muo=.95 p1_sav=.4 p1_dec=.85 p1_soi=1 p1_til=.6 p1_okt=1 p1_div=4 p2_src=4 p2_sav=.35 p2_dec=.75 p2_soi=1 p2_til=.5 p2_div=4 p2_pan=-.3 p3_src=6 p3_muo=.1 p3_sav=.3 p3_div=6 p3_dec=1 p3_att=.7 p3_soi=0 p3_okt=-1 p3_lvl=.62 p3_til=.6 r1_kun=0 r1_koh=1 r1_tek=2 r1_maa=.8 r2_kun=1 r2_koh=2 r2_tek=0 r2_maa=.45 r3_kun=2 r3_koh=0 r3_tek=5 r3_maa=.6 m_sul=.6 rlv=.55 rsz=.8 cycle=4 gain=0.88" },
        { "Hapan haukku", "X.xX.x-xX.x.xX.x;0 0 3 0 0 2 0 6;-;0 2 1 3 -1;1 2 1|x....x..;0;-;0;1|X..x....x.;0 0 2 0;-;0 1;2|9",
          "p1_src=2 p1_okt=-1 p1_sav=.5 p1_muo=.6 p1_dec=.42 p1_soi=2 p1_til=.05 p2_src=10 p2_muo=.4 p2_sav=.7 p2_dec=.2 p2_soi=3 p2_lvl=.5 p2_til=.1 p3_src=7 p3_muo=.15 p3_sav=.7 p3_dec=.8 p3_soi=2 p3_til=.25 r1_kun=0 r1_koh=2 r1_tek=1 r1_maa=.8 r2_kun=2 r2_koh=0 r2_tek=6 r2_maa=.7 r3_kun=1 r3_koh=2 r3_tek=8 r3_maa=.6 scale=3 walk=1 mem=.4 gain=0.68" },
        { "Kahdeksan bittiä", "X.x.X.x.X.x.XxXx;0 0 3 3 0 0 2 1;-;0;1|xxxxxxx;0 1 2 3 2 1;-;0 0 1;0 1|x..X..x...;0 3 0 6;- 9 - 11;0 2;1|8",
          "p1_src=11 p1_okt=-1 p1_muo=.1 p1_sav=.6 p1_dec=.5 p1_soi=2 p1_til=0 p2_src=11 p2_muo=.5 p2_sav=.75 p2_dec=.5 p2_soi=1 p2_okt=1 p2_lvl=.55 p2_til=.3 p3_src=11 p3_muo=1 p3_sav=.8 p3_dec=.3 p3_soi=3 p3_lvl=.55 r1_kun=2 r1_koh=1 r1_tek=9 r1_maa=.6 r2_kun=0 r2_koh=1 r2_tek=8 r2_maa=.4 r3_maa=0 rlv=.12 m_sul=0 gain=0.95" },
        { "Suolta kuuluu", "x.....x...;0 1;-;0 1 2;2|x..x....x..;0 2 1 3;8 8 7 8 6;0 1 -1;1 2|X..........;0;-;0;4|77",
          "p1_src=8 p1_okt=-1 p1_muo=.3 p1_sav=.3 p1_dec=.55 p1_soi=2 p1_til=.35 p2_src=8 p2_muo=.6 p2_sav=.4 p2_dec=.5 p2_soi=1 p2_til=.6 p2_okt=1 p2_pan=-.4 p3_src=0 p3_muo=.25 p3_sav=.3 p3_div=6 p3_dec=1 p3_att=.6 p3_soi=0 p3_lvl=.6 p3_til=.5 r1_kun=1 r1_koh=2 r1_tek=0 r1_maa=.4 r2_kun=0 r2_koh=1 r2_tek=7 r2_maa=.6 r3_kun=2 r3_koh=1 r3_tek=4 r3_maa=.6 m_sul=.45 m_vil=.25 rlv=.5 rsz=.75 swing=.3 cycle=4 gain=0.56" },
        { "Kellopeli rikki", "X.x..x.;0 2 4 1 3;-;0 2 1;2|x.x.x..;0 1 2 3;-;0;1|x........x..;0;-;0;3|51",
          "p1_src=5 p1_muo=.68 p1_sav=.6 p1_dec=.6 p1_soi=1 p1_til=.35 p1_okt=1 p2_src=5 p2_muo=.35 p2_sav=.5 p2_dec=.35 p2_soi=1 p2_pan=-.4 p2_til=.2 p3_src=3 p3_muo=.6 p3_sav=.7 p3_div=4 p3_dec=.7 p3_soi=2 p3_okt=-1 p3_lvl=.66 r1_kun=2 r1_koh=0 r1_tek=8 r1_maa=.75 r2_kun=0 r2_koh=1 r2_tek=9 r2_maa=.35 r3_kun=1 r3_koh=0 r3_tek=6 r3_maa=.5 scale=6 mem=.5 gain=0.76" },
        { "Trancejuna", "x-X-x-X-;0;-;0 1 0 2;1|X.x.x.X.x.x.;0 1 2 1 3 2;-;0 1 2 1;2|x...............;0;-;0;4|2",
          "p1_src=1 p1_okt=-1 p1_muo=.25 p1_sav=.3 p1_dec=.38 p1_soi=2 p1_til=.02 p2_src=1 p2_muo=.7 p2_sav=.5 p2_dec=.5 p2_soi=0 p2_lvl=.62 p2_til=.45 p3_src=1 p3_muo=.85 p3_sav=.42 p3_dec=1 p3_att=.35 p3_soi=0 p3_lvl=.5 p3_til=.5 p3_div=4 r1_kun=0 r1_koh=2 r1_tek=3 r1_maa=1 r2_kun=2 r2_koh=1 r2_tek=7 r2_maa=.55 r3_kun=0 r3_koh=1 r3_tek=6 r3_maa=.3 dlv=.35 m_sul=.15 m_vai=.4 gain=0.75" },
        { "Hidas parvi", "x....;0 2 1 3;0 5 6 0 4;0 1;4|x......;0 1 3;-;0;4|x...........;0 -1;-;0;4|63",
          "p1_src=0 p1_muo=.45 p1_sav=.45 p1_dec=.95 p1_att=.4 p1_soi=0 p1_div=4 p1_til=.5 p1_lvl=.64 p2_src=1 p2_muo=.6 p2_sav=.35 p2_dec=1 p2_att=.55 p2_soi=3 p2_div=4 p2_til=.55 p2_lvl=.55 p2_pan=-.35 p3_src=7 p3_muo=.1 p3_sav=.4 p3_dec=.9 p3_soi=2 p3_div=4 p3_lvl=.55 p3_til=.8 p3_pan=.3 r1_kun=0 r1_koh=2 r1_tek=2 r1_maa=.6 r2_kun=1 r2_koh=0 r2_tek=0 r2_maa=.3 r3_kun=2 r3_koh=1 r3_tek=1 r3_maa=.5 m_sul=.8 rlv=.6 rsz=.85 cycle=4 gain=0.59" },
        { "Koirakuoro", "X...x..x....;0 1 2 0;-;0;3|x..x...;0 2 1 3;-;0 1;2|x.x....;0 1;-;0 2;1|14",
          "p1_src=7 p1_muo=.0 p1_sav=.4 p1_dec=.85 p1_soi=2 p1_okt=0 p1_til=.2 p2_src=7 p2_muo=.5 p2_sav=.6 p2_dec=.8 p2_soi=1 p2_okt=1 p2_pan=-.4 p2_til=.3 p3_src=7 p3_muo=1 p3_sav=.8 p3_dec=.7 p3_soi=3 p3_okt=1 p3_pan=.4 p3_lvl=.62 p3_til=.35 r1_kun=0 r1_koh=1 r1_tek=5 r1_maa=.7 r2_kun=1 r2_koh=2 r2_tek=4 r2_maa=.8 r3_kun=2 r3_koh=0 r3_tek=2 r3_maa=.9 gain=0.83" },
        { "Muistihäiriö", "X.xx.x.x;0 0 2 1 3;-;0 1;1|x..x..x..;0 2 4 3;-;0 2 1;2|X....;0 1 0;-;0;2|99",
          "p1_src=3 p1_muo=.15 p1_sav=.4 p1_dec=.45 p1_soi=2 p1_okt=-1 p1_til=.05 p2_src=4 p2_sav=.6 p2_dec=.55 p2_soi=1 p2_til=.35 p3_src=6 p3_muo=.7 p3_sav=.5 p3_dec=.6 p3_soi=0 p3_lvl=.62 p3_til=.3 r1_kun=0 r1_koh=1 r1_tek=8 r1_maa=.12 r2_kun=2 r2_koh=1 r2_tek=6 r2_maa=.12 r3_kun=1 r3_koh=2 r3_tek=0 r3_maa=.12 mem=.9 cycle=3 scale=2 gain=0.72" },
        { "Tyhjä lava", "X.......;0;-;0;2|........;0;-;0;2|........;0;-;0;2|1",
          "p1_src=0 p1_dec=.5 p1_soi=0 p2_src=5 p2_soi=1 p3_src=7 p3_soi=3 r1_maa=0 r2_maa=0 r3_maa=0 gain=0.63" },
        // Uudet aina loppuun: projektit muistavat presetin numeron. Wavestation-henkiset (v0.2): ristihäivytetyt aaltosekvenssit, matot ja kiertävä vektori
        { "Aaltoasema", "Xxxxxxxx;0;13 14 13 0 13 5 6 14;0 1 0 2 -1 1 0;2;-4 0 2 4 -2 1 3|X;0;-;0 1;4;0 2 4 1|x......;0 2 1;-;0;4|12",
          "p1_src=13 p1_okt=0 p1_sav=.5 p1_muo=.5 p1_hai=.55 p1_div=4 p1_soi=0 p1_lvl=.72 p1_til=.35 p1_dec=1 p2_src=13 p2_okt=-1 p2_sav=.35 p2_muo=.2 p2_hai=1 p2_div=7 p2_soi=0 p2_lvl=.6 p2_til=.3 p2_dec=1 p3_src=5 p3_okt=1 p3_muo=.9 p3_sav=.35 p3_dec=.8 p3_soi=1 p3_div=4 p3_lvl=.5 p3_til=.75 r1_kun=2 r1_koh=0 r1_tek=5 r1_maa=.35 r2_kun=0 r2_koh=1 r2_tek=3 r2_maa=.3 r3_maa=0 vmaa=.45 vrata=1 vaika=2 vkoko=.5 lev=.45 rlv=.42 rsz=.7 m_sul=.2 gain=0.48" },
        { "Revontulet", "x;0;-;0 1 2 1 0;4;-4 -2 0 2 4 1|xxxxx;0 2 1 3 2;14 13 14 - 13;1 0 2;4;0 3 -2|x..........;0 3;-;0;4|31",
          "p1_src=13 p1_okt=0 p1_sav=.32 p1_muo=.5 p1_hai=1 p1_div=6 p1_soi=0 p1_lvl=.68 p1_til=.45 p1_dec=1 p2_src=14 p2_okt=1 p2_sav=.4 p2_muo=.6 p2_hai=.9 p2_div=5 p2_soi=1 p2_lvl=.6 p2_til=.6 p2_dec=1 p3_src=6 p3_okt=0 p3_muo=.2 p3_sav=.3 p3_att=.5 p3_dec=1 p3_div=4 p3_soi=3 p3_lvl=.5 p3_til=.8 r1_kun=1 r1_koh=0 r1_tek=1 r1_maa=.35 r2_kun=0 r2_koh=2 r2_tek=4 r2_maa=.5 r3_maa=0 vmaa=.6 vrata=4 vaika=3 vkoko=.55 lev=.6 rlv=.55 rsz=.85 cycle=4 scale=2 gain=0.77" },
        { "Lasinen meri", "Xxx.xxx;0 1 2 1 3;-;0 1 0 -1;4;0 2 -1 3|x;0;-;0;4;0 -3 2|x........;0 1;-;0;3|45",
          "p1_src=14 p1_okt=1 p1_sav=.42 p1_muo=.5 p1_hai=.7 p1_div=4 p1_soi=0 p1_lvl=.62 p1_til=.5 p1_dec=1 p2_src=0 p2_okt=-1 p2_sav=.3 p2_muo=.42 p2_hai=1 p2_div=7 p2_soi=0 p2_lvl=.66 p2_til=.3 p2_dec=1 p3_src=8 p3_muo=.2 p3_sav=.2 p3_dec=.6 p3_div=2 p3_soi=1 p3_okt=1 p3_lvl=.45 p3_til=.85 r1_kun=2 r1_koh=0 r1_tek=7 r1_maa=.4 r2_kun=2 r2_koh=1 r2_tek=5 r2_maa=.3 r3_maa=0 vmaa=.4 vrata=2 vaika=2 vkoko=.5 lev=.5 rlv=.5 rsz=.8 cycle=4 scale=1 gain=0.51" },
        { "Unikoira", "x;0;-;0 1;4;0 2 -2 3|x....x.....;0 2 1;-;0 1;4|xxxxxxx;0;13 - 14 - 6;0 1;4;-2 0 2|8",
          "p1_src=13 p1_okt=-1 p1_sav=.36 p1_muo=.35 p1_hai=1 p1_div=7 p1_soi=0 p1_lvl=.68 p1_til=.35 p1_dec=1 p2_src=7 p2_muo=.2 p2_sav=.35 p2_dec=.9 p2_div=4 p2_soi=1 p2_lvl=.55 p2_til=.85 p2_pan=-.2 p3_src=13 p3_okt=1 p3_sav=.4 p3_muo=.4 p3_hai=.8 p3_div=4 p3_soi=0 p3_lvl=.52 p3_til=.5 p3_dec=1 r1_kun=0 r1_koh=1 r1_tek=2 r1_maa=.7 r2_kun=2 r2_koh=1 r2_tek=5 r2_maa=.4 r3_kun=1 r3_koh=2 r3_tek=3 r3_maa=.4 vmaa=.35 vrata=1 vaika=3 vkoko=.45 lev=.4 rlv=.55 rsz=.85 cycle=4 gain=0.52" },
        { "Kaamosmatka", "XxxxxxxxXxxxxxxx;0 0 0 2 0 0 1 0;13 13 3 14 13 2 5 13 0;0 1 -1 2 0;2;-3 0 3 1 -1 4 2|x;0;-;0;4;0 2|x..x..x.;0;-;0 1;1|66",
          "p1_src=13 p1_sav=.45 p1_muo=.45 p1_hai=.35 p1_div=2 p1_soi=0 p1_lvl=.68 p1_til=.35 p1_dec=1 p2_src=13 p2_okt=-1 p2_sav=.25 p2_muo=.1 p2_hai=1 p2_div=7 p2_soi=0 p2_lvl=.66 p2_til=.25 p2_dec=1 p3_src=9 p3_okt=-2 p3_muo=.3 p3_sav=.1 p3_dec=.42 p3_soi=2 p3_lvl=.68 p3_til=.05 r1_kun=2 r1_koh=1 r1_tek=3 r1_maa=.7 r2_kun=2 r2_koh=0 r2_tek=3 r2_maa=.45 r3_maa=0 vmaa=.25 vrata=2 vaika=2 vkoko=.4 lev=.4 rlv=.38 rsz=.65 gain=0.59" },
        { "Vektorikappeli", "x;0;-;0;4;0 1 -1|x;0 1;-;0;4;0 -2 2|x;0 2 1;-;0;4;0 3 1|19",
          "p1_src=6 p1_sav=.35 p1_muo=.45 p1_hai=1 p1_div=7 p1_soi=0 p1_lvl=.7 p1_til=.5 p1_dec=1 p2_src=13 p2_sav=.42 p2_muo=.75 p2_hai=1 p2_div=7 p2_soi=0 p2_lvl=.64 p2_til=.4 p2_dec=1 p3_src=14 p3_okt=1 p3_sav=.4 p3_muo=.4 p3_hai=.9 p3_div=6 p3_soi=0 p3_lvl=.58 p3_til=.6 p3_dec=1 r1_kun=1 r1_koh=0 r1_tek=1 r1_maa=.4 r2_maa=0 r3_maa=0 vmaa=.95 vrata=3 vaika=2 vkoko=.75 lev=.5 rlv=.6 rsz=.85 gain=0.56" },
    };
    return p;
}
} // namespace ko
