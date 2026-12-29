// Oikean prosessorin testit ja kuvakaappaukset: PluginTest kansio
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
using namespace juce; static int fails = 0; static void check (bool ok, const char* w) { std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w); if (! ok) ++fails; }
struct Pel : AudioPlayHead { double ppq = 0; bool soi = true; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (125.0); p.setPpqPosition (ppq); p.setIsPlaying (soi); return p; } };
static double aja (KohtausProcessor& p, Pel& h, double s, MidiBuffer m = {}) { AudioBuffer<float> b (2, 256); double e = 0; const int n = (int) (s * 48000 / 256); for (int i = 0; i < n; ++i) { p.processBlock (b, m); m.clear(); e += b.getRMSLevel (0, 0, 256); if (! std::isfinite (b.getSample (0, 0))) ++fails; h.ppq += 256 / 48000.0 * 125 / 60; } return e / n; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File d = File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "render"); d.createDirectory(); Pel h; KohtausProcessor p; p.setPlayHead (&h); p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
    MidiBuffer on; for (int n : { 45, 57, 60, 64 }) on.addEvent (MidiMessage::noteOn (1, n, 0.8f), 0); check (aja (p, h, 3, on) > 0.01, "soi isännän kellossa");
    auto kuva = [&] (KohtausEditor& e, const char* n) { e.pollNow(); aja (p, h, 0.12); e.pollNow(); auto i = e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f); File f = d.getChildFile (n); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (i, o); };
    const int alku = ko::ui::theme(); { std::unique_ptr<KohtausEditor> e (static_cast<KohtausEditor*> (p.createEditor())); auto t = [&] (int x) { ko::ui::setTheme (x); e->teema(); }; t (4); kuva (*e, "soitto.png"); e->setRivi (1); kuva (*e, "savel.png"); p.setCurrentProgram (14); e->setRivi (5); kuva (*e, "padi.png"); p.setCurrentProgram ((int) ko::presetit().size() - 1); p.set ("m_mor", 0.45); e->setRivi (0); kuva (*e, "morfaus.png"); p.setCurrentProgram (14); e->setRivi (2); t (0); kuva (*e, "aani_amber.png"); e->setRivi (0); e->sivu (1); t (4); kuva (*e, "aanet.png"); e->sivu (0); t (14); kuva (*e, "lcd.png"); t (alku); }
    // v0.1:n projekti (ei muoto-riviä eikä uusia parametreja) avautuu ennallaan
    { KohtausProcessor v; v.setCurrentProgram (15); auto t = v.apvts.copyState(); for (int i = t.getNumChildren(); --i >= 0;) { const auto id = t.getChild (i)["id"].toString(); if (id.endsWith ("_hai") || id == "lev" || id.startsWith ("v")) t.removeChild (i, nullptr); }
      t.setProperty ("kuvio", "X.x;0 2;-;0;1|x..;0;7;0;2|x;0;-;0;4|5", nullptr); MemoryBlock mb; AudioProcessor::copyXmlToBinary (*t.createXml(), mb); v.setStateInformation (mb.getData(), (int) mb.getSize()); bool ok = v.kuvio().s[0].isku.n == 3 && v.kuvio().s[0].muoto.v[0] == 0 && v.kuvio().s[1].aani.v[0] == 7; for (auto n : { "p1_hai", "p2_hai", "p3_hai", "lev", "vmaa" }) ok = ok && v.apvts.getRawParameterValue (n)->load() < 0.001f; check (ok, "v0.1:n projekti avautuu ennallaan"); }
    // tilat ja modulaatiopyörä
    { p.setCurrentProgram (0); p.valitseTila (p.tilat().n); check (p.tilat().n == 3 && p.muokattavaTila() == 2 && p.apvts.getRawParameterValue ("m_mor")->load() > 0.99f, "uusi tila syntyy ja kuuluu"); check (ko::kirjoita (p.tilat().k[2]) != ko::kirjoita (p.tilat().k[1]), "uusi tila on muunnelma"); p.set ("m_mor", 0);
      MidiBuffer w; w.addEvent (MidiMessage::controllerEvent (1, 1, 127), 0); aja (p, h, 0.1, w); check (p.morf > 0.99f, "modulaatiopyörä morfaa loppuun"); w.clear(); w.addEvent (MidiMessage::controllerEvent (1, 1, 0), 0); aja (p, h, 0.1, w); check (p.morf < 0.01f, "ja takaisin"); p.poistaTila (2); check (p.tilat().n == 2, "tilan poisto"); p.palauta(); check (p.tilat().n == 3, "PALAA tuo poistetun tilan"); }
    // tilan tallennus
    Random r (5); for (int i = 0; i < 20; ++i) { p.arvo ({}); aja (p, h, 0.2); } p.set ("mem", 0.8); aja (p, h, 2); p.set ("freeze", 1); aja (p, h, 0.1); const float j = p.muisti[0]; MemoryBlock mb; p.getStateInformation (mb); const auto k = ko::kirjoita (p.tilat());
    KohtausProcessor q; Pel h2; q.setPlayHead (&h2); q.setRateAndBufferSizeDetails (48000, 256); q.prepareToPlay (48000, 256); q.setStateInformation (mb.getData(), (int) mb.getSize()); aja (q, h2, 0.1); bool same = ko::kirjoita (q.tilat()) == k; for (auto& m : ko::maaritykset()) same = same && std::abs (p.apvts.getRawParameterValue (m.id)->load() - q.apvts.getRawParameterValue (m.id)->load()) < 1e-4f; check (same, "projekti palautuu"); std::printf ("   jäädytetty muisti %.2f / %.2f\n", j, q.muisti[0].load()); check (std::abs (j - q.muisti[0]) < 0.01f, "jäädytetty muisti palautuu");
    // oma ääni: 330 Hz:n sahalaita, sävel tunnistuu
    { File f = d.getChildFile ("testi.wav"); f.deleteFile(); { WavAudioFormat w; std::unique_ptr<AudioFormatWriter> o (w.createWriterFor (new FileOutputStream (f), 44100, 1, 16, {}, 0)); AudioBuffer<float> b (1, 44100); for (int i = 0; i < 44100; ++i) { const double t = i * 330.0 / 44100; b.setSample (0, i, (float) (0.4 * (2 * (t - std::floor (t)) - 1) * std::exp (-i / 20000.0))); } o->writeFromAudioSampleBuffer (b, 0, 44100); }
      String v; check (p.lataaOma (2, f, v), "oma ääni latautuu"); const double root = p.apvts.state.getProperty ("oma3_root"); std::printf ("   tunnistettu %.1f Hz\n", root); check (std::abs (root - 330) < 4, "sävel tunnistuu"); f.deleteFile(); aja (p, h, 0.5);
      // uudelleenalustus ei saa palauttaa edellistä (tyhjää) samplea
      p.set ("p3_src", ko::lOma); p.set ("p1_mut", 1); p.set ("p2_mut", 1); p.set ("p3_lvl", 1); p.set ("m_tih", 0.6); for (int i = 1; i <= 3; ++i) p.set ("r" + String (i) + "_maa", 0); p.prepareToPlay (48000, 256); check (aja (p, h, 4, on) > 0.002, "oma ääni säilyy uudelleenalustuksessa"); }
    // peruutus
    p.setCurrentProgram (0); const auto a = ko::kirjoita (p.kuvio()); p.arvo ({}); p.palauta(); check (ko::kirjoita (p.kuvio()) == a, "PALAA peruu arvonnan");
    MidiBuffer off; for (int n : { 45, 57, 60, 64 }) off.addEvent (MidiMessage::noteOff (1, n), 0); aja (p, h, 9, off); check (aja (p, h, 0.5) < 1e-4, "hiljenee"); h.soi = false; check (aja (p, h, 1, on) > 0.005, "soi myös ilman isännän kelloa");
    std::printf (fails ? "%d VIRHETTÄ\n" : "Kaikki ok\n", fails); return fails != 0;
}
