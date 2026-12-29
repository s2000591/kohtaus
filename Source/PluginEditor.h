#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Look.h"

// Yhden soittajan askeleet. Pylväs = iskun voima, valittu rivi näkyy tekstinä ja palkkina. Rivin päätä vetämällä pituus muuttuu.
class Askeleet : public juce::Component, public juce::SettableTooltipClient
{
public:
    Askeleet (KohtausProcessor& p, int s) : proc (p), idx (s) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void setRivi (int r) { rivi = r; repaint(); }
    void poll (long tikki, bool osuma);
private:
    juce::Rectangle<float> ruutu (int i) const;
    int osuu (juce::Point<float>, bool& kahva) const;
    void muuta (int i, int v);
    KohtausProcessor& proc; int idx, rivi = 0, kohta = -1, kohtaIsku = -1, alku = 0, veto = -1; float valo = 0; bool pituusVeto = false, tyhjennys = false;
};

// Kolme ympyrää: kun kaksi kohtaa, leikkaus syttyy. Toimii myös logona.
class Kehat : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    std::array<float, 3> taso {}, osuma {}; std::array<std::pair<int, int>, 3> parit {};
};

// Vektori: soittajien tasapaino kolmiossa. Vedä keskipistettä; vaalea piste on se kohta, jossa rata nyt kulkee.
class Vektori : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Vektori (KohtausProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { proc.talletaPalautus(); mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { proc.set ("vx", 0); proc.set ("vy", 0); }
private:
    juce::Point<float> paikka (double x, double y) const;
    KohtausProcessor& proc;
};

// Tilanappi: klikkaus valitsee ja kuuntelee, oikea nappi avaa valikon. Täyttö kertoo, kuinka paljon tila nyt soi.
class TilaNappi : public juce::Component, public juce::SettableTooltipClient
{
public:
    TilaNappi (KohtausProcessor& p, int i) : proc (p), idx (i) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    KohtausProcessor& proc; int idx;
};

class KohtausEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit KohtausEditor (KohtausProcessor&);
    ~KohtausEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void sivu (int);
    void setRivi (int);
    void teema();
    void pollNow() { timerCallback(); }
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int x, int y) override;

private:
    struct Nuppi { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; int sivu = -1; };
    struct Valinta { juce::ComboBox b; juce::Label l; juce::TextButton e, t; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> a; int sivu = -1; bool nuolet = false; };
    struct Kytkin { juce::TextButton b; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> a; int sivu = -1; };
    void timerCallback() override;
    void nuppi (const juce::String& id, const juce::String& nimi, const juce::String& ohje, int area, int sivu);
    void valinta (const juce::String& id, const juce::String& nimi, const juce::String& ohje, int area, int sivu, bool nuolet = false);
    void kytkin (const juce::String& id, const juce::String& nimi, const juce::String& ohje, int area, int sivu);
    void pane (const juce::String& id, int x, int y, int koko);
    void paneV (const juce::String& id, int x, int y, int w);
    void ryhma (juce::GroupComponent&, const juce::String&, int area, int sivu);

    KohtausProcessor& proc; KohtausLook look; Kehat kehat;
    std::map<juce::String, std::unique_ptr<Nuppi>> nupit; std::map<juce::String, std::unique_ptr<Valinta>> valinnat; std::map<juce::String, std::unique_ptr<Kytkin>> kytkimet;
    std::map<juce::GroupComponent*, int> ryhmat;
    juce::GroupComponent gMakrot, gMuisti, gKaistat, gSuhde[3], gSoittaja[3], gHarmonia, gAika, gTila, gVektori;
    juce::ComboBox preset, teemaBox; juce::TextButton pEd, pSe, arpa, undo, sivut[3], rivit[6], padi, lukot[5], omaNappi[3];
    juce::Label sanat[3][2], kirjain[3], lukkoOtsikko, viesti;
    std::unique_ptr<Askeleet> askeleet[3]; Vektori vektori { proc }; ko::ui::NewBadge uusi[11]; kh::ui::EfektiPaneeli efektit { proc.apvts }; std::unique_ptr<TilaNappi> tilat[ko::kTiloja]; juce::Label tilaOtsikko; juce::TextButton muunna;
    juce::MidiKeyboardComponent koskettimet;
    std::unique_ptr<juce::FileChooser> valitsija;
    juce::TooltipWindow vihjeet { this, 500 };
    int nyt = 0, muutos = -1, viestiAika = 0; std::array<int, 3> osumat {}; std::array<float, 3> valo {};
};
