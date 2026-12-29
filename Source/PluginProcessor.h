#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Oletukset.h"
#include "Efektit.h"
#include "ui/EfektiPaneeli.h"
#include "Presetit.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String u8 (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }

class KohtausProcessor : public juce::AudioProcessor
{
public:
    KohtausProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Kohtaus"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return (int) ko::presetit().size(); }
    int getCurrentProgram() override { return ohjelma; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return u8 (ko::presetit()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].nimi); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // viestisäie
    const ko::Kuvio& kuvio() const { return uiTilat.k[(size_t) muokattava]; }        // muokattava tila
    const ko::Tilat& tilat() const { return uiTilat; }
    int muokattavaTila() const { return muokattava; }
    void valitseTila (int i, bool kuuntele = true);     // i == tilojen määrä luo uuden tilan muunnelmana nykyisestä
    void muunna();                                      // muokattavaan tilaan uusi muunnelma
    void poistaTila (int i);
    void setKuvio (const ko::Kuvio&);
    void arvo (const ko::Lukot&, bool padi = false, bool pidaEfektit = false);
    void talletaPalautus();                       // ennen presetin vaihtoa, arvontaa tai kuvion muokkausta
    bool palauta();
    bool voiPalauttaa() const { return ! historia.empty(); }
    bool lataaOma (int s, const juce::File&, juce::String& virhe);
    juce::String omaNimi (int s) const { return apvts.state.getProperty ("oma" + juce::String (s + 1) + "_nimi", "").toString(); }
    void set (const juce::String& id, double v);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState nappaimet;
    std::atomic<int> muutos { 0 };                // kuvio tai tila vaihtui: käyttöliittymä lukee uudestaan
    // näyttö (äänisäie kirjoittaa)
    std::atomic<long> tikki { -1 };
    std::array<std::atomic<bool>, 3> portti;
    std::array<std::atomic<int>, 3> osumia;
    std::array<std::atomic<float>, 3> muisti, taso;
    std::atomic<float> vx { 0 }, vy { 0 }, morf { 0 };

private:
    void lueTila();
    void rakennaOma (int s);
    ko::Moottori moottori; ko::Param param; ko::Tilat uiTilat, odottava, aanen; int muokattava = 0; double pyora = 0; void laheta();
    std::array<std::shared_ptr<const ko::OmaSample>, 3> odottavaOma, uiOma, aaniOma;
    std::vector<std::atomic<float>*> arvot;
    kh::ui::EfektiSilta silta { apvts, &moottori.fx };      // moottorin ja apvts:n jälkeen
    juce::SpinLock lukko; std::atomic<bool> uusiKuvio { true };
    std::array<std::atomic<double>, 3> jaadytetty {}; bool oliJaassa = false; std::atomic<bool> tilaLadattu { false };
    std::vector<juce::ValueTree> historia; int ohjelma = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KohtausProcessor)
};
