# Kohtaus

Rytmisyntikka, jossa **äänet reagoivat toisiinsa vain silloin, kun ne osuvat päällekkäin**. Kolme soittajaa kulkee
tempossa omia, eripituisia kaistojaan. Kun kaksi kohtaa, toinen muuttaa toista: haukku alkaa puhua basson äänellä,
jäätyy kellon säveleen tai murenee.

Pidä sointu pohjassa (tai paina PITO) ja kierrä makroja. ARVO tekee uuden kohtauksen, ja lukoilla pidät siitä sen, mistä pidät.
Windows VST3 ja erillinen ohjelma. Tekijä Attic Workshop.

![Kohtaus](docs/kuvat/soitto.png)

## Uutta 0.5.0

Efektimoduulissa on viisi uutta valintaa listojen lopussa: **Kompressori** (väri), **Pumppu** ja **Binauraali** (liike), **Pakkaus** ja **Kielipari** (outo). Vanhat presetit ja projektit toimivat. Jos olet piirtänyt DAWiin automaatiota **efektin valinnalle**, tarkista se, koska listat pitenivät.

Kirjasto on uudempi ja kevyempi. 259 vanhaa koetta on bitilleen samoja. Ei kokeiltu DAWissa.

## Makrot

| Makro | Mitä tekee |
|---|---|
| **Tiheys** | Keskellä kuvio soi kuten se on kirjoitettu. Alas: vain tärkeimmät iskut. Ylös: tauot täyttyvät hiljaisilla haamunuoteilla |
| **Vaihe** | Kuinka kauas eripituiset kaistat ajautuvat toisistaan: paluu yhteen 1, 2 tai 4 tahdin välein, vapaa, tai lisäkierto (+1, +2) |
| **Kohtaamiset** | Kuinka rajusti äänet muuttavat toisiaan |
| **Sulaminen** | Terävistä askelista kohti padia |
| **Villiys** | Kuinka usein sävel karkaa. Noin 75:een asti pysytään soinnussa tai asteikossa |
| **Kirkkaus** | Kaikkien sävy yhtä aikaa |

**Kertymä** antaa kohtaamisten jättää jäljen: vaikutus kasvaa jakson edetessä ja nollautuu jakson vaihtuessa.
**Jäädytä** pysäyttää sen hyvään kohtaan ja tallentaa tilan projektiin.

Sama kohta biisiä kuulostaa aina samalta, myös satunnaisuuden osalta: kaikki lasketaan paikasta, ei arvota soittaessa.

## Kaistat

Jokaisella soittajalla on kuusi riviä: isku, sävel, **ääni** (aaltosekvenssi: askel voi vaihtaa äänilähdettä), sävy, pituus ja muoto.
Jokaisella rivillä on oma pituutensa: vedä rivin päässä olevaa pystypalkkia. Sävelet ovat asteita soitetusta nuotista,
joko soinnun säveliä tai asteikkoa pitkin. Yhdestä koskettimesta tulee kolmisointu.

Mykistetty soittaja muuttaa silti muita, joten siitä saa näkymättömän modulaattorin.

## Efektit (v0.4)

Viisi paikkaa sarjassa, kustakin yksi efekti kerrallaan: **Väri** (säröt, saturaatio), **Liike** (kuorot, phaser, portti …),
**Outo** (raepilvi, raerytmi, sointukielet, venytys …), **Viive** ja **Kaiku**. Nuppien nimet vaihtuvat efektin mukaan, ja
**Jäädytä** jättää sitä tukevan efektin soimaan. Kaikki tallentuu presettiin ja projektiin. ARVO arpoo myös efektit, ellei
EFEKTIT-lukko ole päällä. Soittajan **Tila** määrää, kuinka paljon ääntä menee viiveeseen ja kaikuun.

Presetit Raesade, Rikkinäinen levysoitin ja Laulava luola esittelevät niitä. Vanhojen projektien viive ja kaiku
muuntuvat automaattisesti.

![Efektit](docs/kuvat/efektit.png)

## Morfaus ja tilat (v0.3)

Kuviolla voi olla 1–4 tilaa. **Morfaus**-nuppi tai **modulaatiopyörä** kulkee niiden läpi: iskut vaihtavat kuviota yksi
kerrallaan, heikot tahdinosat ensin ja ykkönen viimeisenä, joten välissäkin on toimiva rytmi. **+** tekee uuden tilan
muunnelmana nykyisestä ja **MUUNNA** arpoo muokattavan tilan rytmin uusiksi. Pyörä vie nupin kohdasta viimeiseen tilaan.
Kokeile presettiä Muodonmuuttaja.

## Aaltosekvenssit ja padit (v0.2)

- **Häivytys** (soittajan säädin): jokainen askel häipyy seuraavaan sen sijaan, että se alkaisi alusta. Näin syntyvät
  Wavestation-henkiset vaeltavat matot.
- **Muoto**-rivi siirtää aaltomuotoa askeleittain, **Ääni**-rivi vaihtaa koko äänilähteen.
- **Vektori**: soittajien tasapaino kolmiossa. Piste kiertää valittua rataa tempossa, joka kierroksella samalla tavalla.
- Uudet äänet **Matto** ja **Lasi**.
- **ARVO PADEJA** vaihtaa arvonnan rytmeistä padeihin.

Kokeile presettejä Aaltoasema, Revontulet, Lasinen meri, Unikoira, Kaamosmatka ja Vektorikappeli.

## Kohtaamiset

"Kun **A** soi, **C** *murisee*." Suhteita on kolme. Kaksi vastakkaista suhdetta muodostaa takaisinkytkennän.

| Teko | Mitä tapahtuu |
|---|---|
| murisee | toinen ääni moduloi kohteen vaihetta ääninopeudella (FM mille tahansa äänelle) |
| puhuu | vokooderi: kohde puhuu toisen äänellä |
| jäätyy | kohde jää silmukaksi, joka soi toisen soittajan sävelessä |
| väistää | kohde vaimenee toisen tahdissa |
| tarttuu | sävel liukuu toisen säveleen (lähin oktaavi) |
| soi | kohde näppäilee toisen säveleen viritettyjä kieliä |
| taittuu | aaltotaittaja, jota toinen ääni ohjaa |
| kaikuu | kohde heitetään tahdistettuun kaikuun |
| murenee | bitit ja näytetaajuus putoavat |
| kimpoaa | nuotti toistuu nopeasti |

## Äänilähteet

Aalto (6 aaltopankkia), Supersaha, Pulssi, FM, Kieli, Kello, Kuoro, Haukku, Kupla, Syke, Metalli, Bitti, Matto, Lasi ja **Oma**: vedä
äänitiedosto soittajan kohdalle (6 s, tallentuu projektiin). Ohjelma tunnistaa sävelkorkeuden.

## Rakentaminen

```
git clone --recursive https://github.com/s2000591/kohtaus
cmake -B build -A x64
cmake --build build --config Release
```

- `tests/MoottoriTest.cpp`: moottorin testit ja demot ilman JUCEa (`g++ -std=c++17 -O2 -ISource -Ilib/kirjasto/include`)
- `tests/PluginTest.cpp`: koko liitännäinen ja kuvakaappaukset (`-DKO_BUILD_TESTS=ON`)

Aaltotaulut, haukku, kaistasekvensseri ja kohtaamiset ovat [kirjastossa](https://github.com/s2000591/kirjasto).
Fontit: IBM Plex Mono ja VT323 (SIL Open Font License, `Resources/`).
