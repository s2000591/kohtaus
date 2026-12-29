#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Sampler.h"
#include <juce_audio_formats/juce_audio_formats.h>
using namespace juce;

static StringArray valinnat (const String& id)
{
    StringArray a; const auto k = id.fromLastOccurrenceOf ("_", false, false);
    if (id == "key") return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (id == "scale") { for (int i = 0; i < ko::kAsteikot; ++i) a.add (u8 (ko::asteikkoNimi (i))); return a; }
    if (id == "walk") return { u8 ("Soinnun säveliä"), "Asteikkoa" };
    if (id == "cycle") return { "1 tahti", "2 tahtia", "4 tahtia", "8 tahtia", "16 tahtia", "32 tahtia" };
    if (id == "vrata") return { "Paikallaan", u8 ("Ympyrä"), "Kahdeksikko", "Kolmio", "Vaellus" };
    if (id == "vaika") return { "1 tahti", "2 tahtia", "4 tahtia", "8 tahtia", "16 tahtia" };
    if (k == "src") { for (int i = 0; i < ko::lCount; ++i) a.add (u8 (ko::lahdeNimi (i))); return a; }
    if (k == "soi") return { "Sointu", "Arppi", "Matalin", "Ylin" };
    if (k == "div") return { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8.", "1/4", "1/2" };
    if (k == "kun" || k == "koh") return { "A", "B", "C" };
    if (k == "tek") for (int i = 0; i < kfx::Kohtaaminen::kTeot; ++i) a.add (u8 (kfx::Kohtaaminen::name (i)));
    return a;
}
static String naytto (const String& id, float v)
{
    const auto k = id.fromLastOccurrenceOf ("_", false, false);
    if (id == "m_vai") { const int p = kseq::Kaistat::palautus (v), r = kseq::Kaistat::kierto (v); return p > 0 ? String (p) + " ta" : r == 0 ? "vapaa" : "+" + String (r); }
    if (id == "m_tih") return v < 0.499f || v > 0.501f ? String (roundToInt ((v - 0.5f) * 200)) : String ("0");
    if (id == "m_kir") return String (roundToInt ((v - 0.5f) * 200));
    if (k == "dec") return v > 0.985f ? "pito" : v < 0.45f ? String (roundToInt (20 * std::pow (150.0f, v))) + " ms" : String (0.02f * std::pow (150.0f, v), 1) + " s";
    if (k == "hai") return v < 0.006f ? String ("pois") : String (roundToInt (v * 100));
    if (k == "pan") return std::abs (v) < 0.01f ? String ("0") : (v < 0 ? "V" : "O") + String (roundToInt (std::abs (v) * 100));
    return String (roundToInt (v * 100));
}
static AudioProcessorValueTreeState::ParameterLayout asettelu()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& m : ko::maaritykset())
    {
        const String id = m.id; const ParameterID pid { id, 1 };
        String n = u8 (m.nimi); if (id[0] == 'p') n = String::charToString ((juce_wchar) ('A' + id[1] - '1')) + " " + n; else if (id[0] == 'r') n = "Kohtaaminen " + id.substring (1, 2) + " " + n;
        if (m.laji == 2) l.add (std::make_unique<AudioParameterBool> (pid, n, m.def > 0.5));
        else if (m.laji == 1) { const auto v = valinnat (id); if (v.isEmpty()) l.add (std::make_unique<AudioParameterInt> (pid, n, (int) m.lo, (int) m.hi, (int) m.def)); else l.add (std::make_unique<AudioParameterChoice> (pid, n, v, (int) m.def)); }
        else l.add (std::make_unique<AudioParameterFloat> (pid, n, NormalisableRange<float> ((float) m.lo, (float) m.hi), (float) m.def, AudioParameterFloatAttributes().withStringFromValueFunction ([id] (float v, int) { return naytto (id, v); })));
    }
    kh::ui::lisaaEfektit (l);
    return l;
}

KohtausProcessor::KohtausProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "KOHTAUS", asettelu())
{
    for (auto& m : ko::maaritykset()) arvot.push_back (apvts.getRawParameterValue (m.id));
    for (int i = 0; i < 3; ++i) { portti[(size_t) i] = false; osumia[(size_t) i] = 0; muisti[(size_t) i] = 0; taso[(size_t) i] = 0; }
    setCurrentProgram (0); historia.clear();
}
bool KohtausProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
void KohtausProcessor::prepareToPlay (double fs, int)
{
    moottori.prepare (fs); silta.prepare (fs);
    for (int s = 0; s < 3; ++s) moottori.setOma (s, aaniOma[(size_t) s]);
    { const SpinLock::ScopedLockType l (lukko); odottavaOma = uiOma; uusiKuvio = true; }     // jonossa voi olla vaihdettu, vanha sample
    oliJaassa = false; tilaLadattu = true;
}

void KohtausProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return;
    if (uusiKuvio)
    {
        const SpinLock::ScopedTryLockType l (lukko);
        // vanha sample jää viestisäikeen haltuun (uiOma, odottavaOma), joten täällä ei vapauteta muistia
        if (l.isLocked()) { aanen = odottava; for (size_t s = 0; s < 3; ++s) if (aaniOma[s] != odottavaOma[s]) { moottori.setOma ((int) s, odottavaOma[s]); aaniOma[s].swap (odottavaOma[s]); } uusiKuvio = false; }
    }
    ko::lueParam ([this] (size_t i, const std::vector<std::string>&) { return arvot[i]->load(); }, param, moottori.kaistat);
    // modulaatiopyörä vie nupin kohdasta kohti viimeistä tilaa
    auto morfaa = [this] { const double m = param.morfaus + pyora * (1.0 - param.morfaus); ko::asetaTilat (moottori.kaistat, aanen, m); morf = (float) m; };
    morfaa();
    if (param.jaada && (! oliJaassa || tilaLadattu)) for (size_t i = 0; i < 3; ++i) { if (! oliJaassa && ! tilaLadattu) jaadytetty[i] = moottori.muisti ((int) i); moottori.jaadytetty[i] = jaadytetty[i]; }
    oliJaassa = param.jaada; tilaLadattu = false;
    moottori.set (param); silta.aseta();

    double bpm = 120, ppq = 0; bool soi = false;
    if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { bpm = p->getBpm().orFallback (120.0); if (auto q = p->getPpqPosition()) { ppq = *q; soi = p->getIsPlaying(); } }
    nappaimet.processNextMidiBuffer (midi, 0, n, true);
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int done = 0;
    auto aja = [&] (int asti) { if (asti > done) { moottori.process (L + done, R + done, asti - done, bpm, soi, ppq + done * bpm / 60.0 / getSampleRate()); done = asti; } };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); aja (jlimit (0, n, meta.samplePosition));
        if (m.isNoteOn()) moottori.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) moottori.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) moottori.bend ((m.getPitchWheelValue() - 8192) / 8192.0 * 2.0);
        else if (m.isControllerOfType (1)) { pyora = m.getControllerValue() / 127.0; morfaa(); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) moottori.kaikkiPois();
    }
    aja (n);
    tikki = moottori.nayttoTikki; vx = (float) moottori.vektoriX(); vy = (float) moottori.vektoriY();
    for (int i = 0; i < 3; ++i) { portti[(size_t) i] = moottori.portti (i); osumia[(size_t) i] = moottori.osumia (i); muisti[(size_t) i] = (float) moottori.muisti (i); taso[(size_t) i] = (float) moottori.tasoOf (i); }
}

void KohtausProcessor::set (const String& id, double v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); }
void KohtausProcessor::laheta()
{
    apvts.state.setProperty ("kuvio", String (ko::kirjoita (uiTilat)), nullptr);
    { const SpinLock::ScopedLockType l (lukko); odottava = uiTilat; for (size_t s = 0; s < 3; ++s) odottavaOma[s] = uiOma[s]; uusiKuvio = true; }
    ++muutos;
}
void KohtausProcessor::setKuvio (const ko::Kuvio& k) { uiTilat.k[(size_t) muokattava] = k; laheta(); }
static uint32_t arpaluku() { return (uint32_t) Random::getSystemRandom().nextInt (0x7ffffff) + 1; }
void KohtausProcessor::valitseTila (int i, bool kuuntele)
{
    i = jlimit (0, jmin (ko::kTiloja - 1, uiTilat.n), i);
    if (i == uiTilat.n) { talletaPalautus(); uiTilat.k[(size_t) i] = ko::muunnelma (kuvio(), arpaluku()); ++uiTilat.n; }
    muokattava = i; laheta();
    if (kuuntele) set ("m_mor", uiTilat.n > 1 ? i / (double) (uiTilat.n - 1) : 0.0);     // kuulet sen tilan, jota muokkaat
}
void KohtausProcessor::muunna() { talletaPalautus(); setKuvio (ko::muunnelma (kuvio(), arpaluku())); }
void KohtausProcessor::poistaTila (int i)
{
    if (uiTilat.n < 2 || i < 0 || i >= uiTilat.n) return;
    talletaPalautus(); for (int k = i; k + 1 < uiTilat.n; ++k) uiTilat.k[(size_t) k] = uiTilat.k[(size_t) k + 1]; --uiTilat.n; valitseTila (jmin (muokattava, uiTilat.n - 1));
}
void KohtausProcessor::talletaPalautus()
{
    auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr);
    historia.push_back (t); if (historia.size() > 30) historia.erase (historia.begin());
}
bool KohtausProcessor::palauta()
{
    if (historia.empty()) return false;
    auto t = historia.back(); historia.pop_back(); apvts.replaceState (t.createCopy()); lueTila(); return true;
}
void KohtausProcessor::setCurrentProgram (int i)
{
    ohjelma = jlimit (0, getNumPrograms() - 1, i); const auto& p = ko::presetit()[(size_t) ohjelma];
    auto a = ko::oletukset(); ko::lisaaTeksti (a, p.arvot);
    for (auto& x : a) if (x.first != "latch" && x.first != "m_mor") set (x.first, x.second);          // pito on soittotapa, ei osa ääntä
    kh::ui::asetaEfektit (apvts, ko::efektit (a));
    set ("m_mor", 0); uiTilat = ko::lueTilat (p.kuvio); muokattava = 0; laheta();
}
void KohtausProcessor::arvo (const ko::Lukot& l, bool padi, bool pidaEfektit)
{
    talletaPalautus(); auto k = kuvio();
    for (auto& m : ko::arvo (k, l, arpaluku(), padi)) set (m.first, m.second);
    if (! pidaEfektit) kh::ui::asetaEfektit (apvts, ko::arvoEfektit (arpaluku(), padi));
    // muut tilat syntyvät muunnelmina uudesta, jotta morfaus pysyy samassa maailmassa
    if (! l.rytmi) for (int i = 0; i < uiTilat.n; ++i) if (i != muokattava) uiTilat.k[(size_t) i] = ko::muunnelma (k, arpaluku());
    setKuvio (k);
}

bool KohtausProcessor::lataaOma (int s, const File& f, String& virhe)
{
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (! r || r->lengthInSamples < 32 || r->sampleRate <= 0) { virhe = "En pysty lukemaan: " + f.getFileName(); return false; }
    const int n = (int) jmin (r->lengthInSamples, (int64) (6.0 * r->sampleRate)); AudioBuffer<float> b ((int) jmax (1u, r->numChannels), n); r->read (&b, 0, n, 0, true, true);
    ksamp::SampleData d; d.ch[0].resize ((size_t) n); float pk = 0; for (int i = 0; i < n; ++i) { float x = 0; for (int c = 0; c < b.getNumChannels(); ++c) x += b.getSample (c, i); x /= (float) b.getNumChannels(); d.ch[0][(size_t) i] = x; pk = jmax (pk, std::abs (x)); }
    if (pk < 1e-4f) { virhe = f.getFileName() + " on hiljainen"; return false; }
    d.channels = 1; d.length = n; d.rate = r->sampleRate; ksamp::analyze (d);
    MemoryBlock mb ((size_t) n * 2); auto* w = static_cast<int16_t*> (mb.getData()); for (int i = 0; i < n; ++i) w[i] = (int16_t) roundToInt (d.ch[0][(size_t) i] / pk * 32000.0f);
    talletaPalautus(); const auto o = "oma" + String (s + 1) + "_"; auto& t = apvts.state;
    t.setProperty (o + "nimi", f.getFileNameWithoutExtension(), nullptr); t.setProperty (o + "rate", d.rate, nullptr); t.setProperty (o + "root", d.rootHz > 20 ? d.rootHz : 261.63, nullptr); t.setProperty (o + "data", mb.toBase64Encoding(), nullptr);
    rakennaOma (s); set ("p" + String (s + 1) + "_src", ko::lOma); set ("p" + String (s + 1) + "_muo", 0.0); laheta(); return true;
}
void KohtausProcessor::rakennaOma (int s)
{
    const auto o = "oma" + String (s + 1) + "_"; const auto t = apvts.state.getProperty (o + "data", "").toString(); MemoryBlock mb;
    if (t.isEmpty() || ! mb.fromBase64Encoding (t) || mb.getSize() < 64) { uiOma[(size_t) s] = nullptr; return; }
    auto q = std::make_shared<ko::OmaSample>(); const auto* w = static_cast<const int16_t*> (mb.getData()); q->data.resize (mb.getSize() / 2); for (size_t i = 0; i < q->data.size(); ++i) q->data[i] = w[i] / 32768.0f;
    q->rate = jlimit (1000.0, 400000.0, (double) apvts.state.getProperty (o + "rate", 48000.0)); q->rootHz = jlimit (15.0, 8000.0, (double) apvts.state.getProperty (o + "root", 261.63)); uiOma[(size_t) s] = q;
}
void KohtausProcessor::lueTila()
{
    ohjelma = jlimit (0, getNumPrograms() - 1, (int) apvts.state.getProperty ("ohjelma", 0));
    for (int s = 0; s < 3; ++s) rakennaOma (s);
    for (int i = 0; i < 3; ++i) jaadytetty[(size_t) i] = (double) apvts.state.getProperty ("jaa" + String (i + 1), 0.0);
    tilaLadattu = true; uiTilat = ko::lueTilat (apvts.state.getProperty ("kuvio", "").toString().toStdString()); muokattava = jmin (muokattava, uiTilat.n - 1); laheta();
}
void KohtausProcessor::getStateInformation (MemoryBlock& d)
{
    auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); for (int i = 0; i < 3; ++i) t.setProperty ("jaa" + String (i + 1), jaadytetty[(size_t) i].load(), nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void KohtausProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) 
    {
        const auto t = ValueTree::fromXml (*x); const bool vanha = ! t.getChildWithProperty ("id", "fx4_efe").isValid();     // ennen replaceStatea: se lisää puuttuvat parametrit
        apvts.replaceState (t.createCopy());
        if (vanha)        // v0.1–0.3: viive, kaiku ja leveys efektiketjuksi
        { std::map<std::string, double> v; for (int i = 0; i < t.getNumChildren(); ++i) { const auto k = t.getChild (i)["id"].toString().toStdString(); if (ko::vanhaEfektiavain (k)) v[k] = (double) t.getChild (i)["value"]; } kh::ui::asetaEfektit (apvts, ko::vanhoista (v)); }
        lueTila();
    }
}
AudioProcessorEditor* KohtausProcessor::createEditor() { return new KohtausEditor (*this); }
#ifndef KO_NO_PLUGIN_ENTRY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KohtausProcessor(); }
#endif
