#include "PluginEditor.h"
using namespace juce;
namespace ui = ko::ui;
static const Colour kOsuma (0xffffffff);

// ===============================================================================================================
Rectangle<float> Askeleet::ruutu (int i) const { const float w = ((float) getWidth() - 14.0f) / (float) kseq::kAskeleet; return { (float) i * w + (float) (i / 4) * 0.0f, 0.0f, w - 3.0f, (float) getHeight() }; }
int Askeleet::osuu (Point<float> p, bool& kahva) const
{
    const int n = ko::rivi (proc.kuvio().s[(size_t) idx], rivi).n; const auto r = ruutu (n - 1); kahva = std::abs (p.x - (r.getRight() + 4.0f)) < 7.0f;
    const float w = ruutu (1).getX(); return jlimit (0, kseq::kAskeleet - 1, (int) (p.x / w));
}
void Askeleet::paint (Graphics& g)
{
    const auto p = ui::palOf (*this); const auto& s = proc.kuvio().s[(size_t) idx]; const auto& v = ko::rivi (s, rivi);
    for (int i = 0; i < kseq::kAskeleet; ++i)
    {
        const auto r = ruutu (i).reduced (0.5f, 1.0f); const bool in = i < v.n, on = i == kohta && in;
        g.setColour (in ? ui::panelOf (p).withMultipliedAlpha (i / 4 % 2 ? 0.75f : 1.0f) : p.bg.interpolatedWith (p.dim, 0.08f)); g.fillRoundedRectangle (r, 3.0f);
        if (! in) { g.setColour (p.dim.withAlpha (0.35f)); g.drawRoundedRectangle (r, 3.0f, 0.7f); continue; }
        const int x = v.v[(size_t) i];
        if (rivi == ko::rIsku)
        {
            if (x > 0) { auto b = r.reduced (3.0f); b = b.removeFromBottom (b.getHeight() * (x == 1 ? 0.33f : x == 2 ? 0.66f : 1.0f)); g.setColour ((x == 3 ? p.bright : p.mid).withAlpha (x == 1 ? 0.6f : 1.0f)); g.fillRoundedRectangle (b, 2.0f); }
        }
        else if (rivi == ko::rAani)
        {
            if (x >= 0) { g.setColour (p.mid.withAlpha (0.85f)); g.fillRoundedRectangle (r.reduced (2.0f), 2.0f); }
            g.setColour (x >= 0 ? p.bg : p.dim); g.setFont (ui::mono (13.0f, true)); g.drawText (x < 0 ? "oma" : ko::lahdeLyhyt (x), r, Justification::centred, false);
        }
        else if (rivi == ko::rPituus)
        {
            static const float L[5] = { 0.15f, 0.3f, 0.55f, 0.8f, 1.0f }; static const char* T[5] = { "1/4", "1/2", "1", "2", "4" };
            auto b = r.reduced (3.0f, 0.0f).withSizeKeepingCentre (r.getWidth() - 6.0f, 9.0f).translated (0, 9.0f); g.setColour (p.dim); g.fillRoundedRectangle (b, 2.0f); g.setColour (p.mid); g.fillRoundedRectangle (b.withWidth (b.getWidth() * L[jlimit (0, 4, x)]), 2.0f);
            g.setColour (p.bright); g.setFont (ui::mono (13.0f, true)); g.drawText (T[jlimit (0, 4, x)], r.withTrimmedBottom (22.0f), Justification::centred, false);
        }
        else
        {
            const float lim = rivi == ko::rSavel ? 7.0f : 4.0f, mid = r.getCentreY(), h = jlimit (-1.0f, 1.0f, (float) x / lim) * (r.getHeight() * 0.5f - 4.0f);
            g.setColour (p.dim); g.fillRect (r.getX() + 3.0f, mid - 0.5f, r.getWidth() - 6.0f, 1.0f); g.setColour (p.mid.withAlpha (0.75f)); g.fillRoundedRectangle (r.getX() + 4.0f, jmin (mid, mid - h), r.getWidth() - 8.0f, std::abs (h), 2.0f);
            g.setColour (p.bright); g.setFont (ui::mono (14.0f, true)); g.drawText (x > 0 ? "+" + String (x) : String (x), r, Justification::centred, false);
        }
        if (on) { g.setColour (kOsuma.withAlpha (0.08f + 0.20f * valo)); g.fillRoundedRectangle (r, 3.0f); g.setColour (p.bright.interpolatedWith (kOsuma, valo)); g.drawRoundedRectangle (r, 3.0f, 1.6f + 2.0f * valo); }
    }
    // muilla riveillä iskut näkyvät ohuena viivana ylhäällä, jotta sävel löytyy oikealle iskulle
    if (rivi != ko::rIsku && s.isku.n == v.n) for (int i = 0; i < v.n; ++i) if (s.isku.v[(size_t) i] > 0) { const auto r = ruutu (i); g.setColour (p.bright.withAlpha (0.7f)); g.fillRect (r.getX() + 5.0f, 3.0f, r.getWidth() - 10.0f, 2.0f); }
    const auto e = ruutu (v.n - 1); g.setColour (p.bright.withAlpha (0.85f)); g.fillRoundedRectangle (e.getRight() + 2.0f, 6.0f, 4.0f, (float) getHeight() - 12.0f, 2.0f);
}
void Askeleet::muuta (int i, int x)
{
    auto k = proc.kuvio(); auto& r = ko::rivi (k.s[(size_t) idx], rivi); x = jlimit (ko::riviMin (rivi), ko::riviMax (rivi), x);
    if (i >= r.n || r.v[(size_t) i] == x) return; r.v[(size_t) i] = (int8_t) x; proc.setKuvio (k); repaint();
}
void Askeleet::mouseDown (const MouseEvent& e)
{
    proc.talletaPalautus(); const int i = osuu (e.position, pituusVeto); if (pituusVeto) return;
    const auto& r = ko::rivi (proc.kuvio().s[(size_t) idx], rivi); if (i >= r.n) { veto = -1; pituusVeto = true; mouseDrag (e); return; }
    veto = i; alku = r.v[(size_t) i];
    if (rivi == ko::rAani && e.mods.isPopupMenu() == false)
    {
        PopupMenu m; m.addItem (1, "soittajan oma", true, alku < 0); m.addSeparator(); for (int q = 0; q < ko::lCount; ++q) m.addItem (q + 2, u8 (ko::lahdeNimi (q)), true, q == alku);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (ruutu (i).toNearestInt())), [this, i] (int x) { if (x > 0) muuta (i, x - 2); }); return;
    }
    if (e.mods.isPopupMenu()) { muuta (i, ko::riviOletus (rivi)); veto = -1; return; }
    if (rivi == ko::rIsku) { tyhjennys = alku > 0 && ! e.mods.isShiftDown(); muuta (i, e.mods.isShiftDown() ? (alku == 3 ? 2 : 3) : alku == 0 ? 2 : 0); }
}
void Askeleet::mouseDrag (const MouseEvent& e)
{
    if (pituusVeto)
    {
        const int n = jlimit (1, kseq::kAskeleet, (int) std::lround ((e.position.x + 2.0f) / ruutu (1).getX())); auto k = proc.kuvio(); auto& r = ko::rivi (k.s[(size_t) idx], rivi);
        if (n != r.n) { r.n = n; proc.setKuvio (k); repaint(); } return;
    }
    if (veto < 0 || rivi == ko::rAani) return; bool h; const int dy = -e.getDistanceFromDragStartY();
    if (rivi == ko::rIsku) { const int i = osuu (e.position, h); if (std::abs (dy) > 14 && i == veto) muuta (veto, jlimit (1, 3, (alku > 0 ? alku : 2) + dy / 16)); else if (i != veto) muuta (i, tyhjennys ? 0 : 2); }
    else muuta (veto, alku + dy / (rivi == ko::rSavel ? 7 : 12));
}
void Askeleet::mouseMove (const MouseEvent& e) { bool k; osuu (e.position, k); setMouseCursor (k ? MouseCursor::LeftRightResizeCursor : rivi == ko::rIsku || rivi == ko::rAani ? MouseCursor::PointingHandCursor : MouseCursor::UpDownResizeCursor); }
void Askeleet::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) { bool k; const int i = osuu (e.position, k); if (std::abs (w.deltaY) > 0.01f) muuta (i, ko::rivi (proc.kuvio().s[(size_t) idx], rivi).v[(size_t) i] + (w.deltaY > 0 ? 1 : -1)); }
void Askeleet::poll (long t, bool osuma)
{
    int uusi = -1;
    if (t >= 0)
    {
        kseq::Kaistat k; ko::Param q; ko::lueParam ([this] (size_t i, const std::vector<std::string>& id) { return proc.apvts.getRawParameterValue (id[i])->load(); }, q, k); ko::asetaKuvio (k, proc.kuvio());
        const int n = ko::rivi (k.soittaja[(size_t) idx], rivi).n; const long a = k.kohta (idx, t); uusi = (int) (((a % n) + n) % n);
    }
    const float v = osuma ? 1.0f : valo * 0.80f; if (uusi != kohta || std::abs (v - valo) > 0.02f) { kohta = uusi; valo = v; repaint(); } else valo = v;
}

// ===============================================================================================================
Point<float> Vektori::paikka (double x, double y) const { const float r = (float) jmin (getWidth(), getHeight()) * 0.5f - 18.0f; return { (float) getWidth() * 0.5f + (float) x * r, (float) getHeight() * 0.5f - (float) y * r }; }
void Vektori::paint (Graphics& g)
{
    static const double c[3][2] = { { -.87, .5 }, { .87, .5 }, { 0, -1 } }; const auto p = ui::palOf (*this); auto v = [this] (const char* i) { return (double) proc.apvts.getRawParameterValue (i)->load(); };
    const double m = v ("vmaa"), x0 = v ("vx"), y0 = v ("vy"), koko = v ("vkoko"); const int rata = (int) v ("vrata"); Path t; for (int i = 0; i < 3; ++i) { const auto q = paikka (c[i][0], c[i][1]); if (i) t.lineTo (q); else t.startNewSubPath (q); } t.closeSubPath();
    g.setColour (ui::panelOf (p)); g.fillPath (t); g.setColour (p.dim); g.strokePath (t, PathStrokeType (1.2f)); const float al = m > 0.005 ? 1.0f : 0.35f;
    Path r; for (int i = 0; i <= 96; ++i) { double x = x0, y = y0; ko::vektoriPiste (rata, i / 96.0, koko, x, y); const auto q = paikka (x, y); if (i) r.lineTo (q); else r.startNewSubPath (q); } g.setColour (p.mid.withAlpha (0.7f * al)); g.strokePath (r, PathStrokeType (1.4f));
    double w[3]; ko::vektoriTasot (proc.vx, proc.vy, m, w); g.setFont (ui::mono (13.0f, true));
    for (int i = 0; i < 3; ++i) { const auto a = ui::area (i); const auto q = paikka (c[i][0], c[i][1]); const float s = 9.0f + 5.0f * (float) w[i]; g.setColour (ui::base().bg); g.fillEllipse (Rectangle<float> (s * 2, s * 2).withCentre (q)); g.setColour (a.mid.withAlpha (0.2f + 0.5f * (float) jmin (1.4, w[i]) / 1.4f)); g.fillEllipse (Rectangle<float> (s * 2, s * 2).withCentre (q)); g.setColour (a.bright); g.drawText (String::charToString ((juce_wchar) ('A' + i)), Rectangle<float> (24, 18).withCentre (q), Justification::centred, false); }
    g.setColour (p.mid.withAlpha (al)); g.drawEllipse (Rectangle<float> (10, 10).withCentre (paikka (x0, y0)), 1.5f); g.setColour (p.bright.withAlpha (al)); g.fillEllipse (Rectangle<float> (9, 9).withCentre (paikka (proc.vx, proc.vy)));
}
void Vektori::mouseDrag (const MouseEvent& e)
{
    const float r = (float) jmin (getWidth(), getHeight()) * 0.5f - 18.0f; proc.set ("vx", jlimit (-1.0, 1.0, (e.position.x - getWidth() * 0.5) / r)); proc.set ("vy", jlimit (-1.0, 1.0, (getHeight() * 0.5 - e.position.y) / r));
    if (proc.apvts.getRawParameterValue ("vmaa")->load() < 0.005f) proc.set ("vmaa", 0.7);      // vetäminen ottaa vektorin käyttöön
    repaint();
}

// ===============================================================================================================
void TilaNappi::paint (Graphics& g)
{
    const auto p = ui::palOf (*this); const auto r = getLocalBounds().toFloat().reduced (1.0f); const int n = proc.tilat().n; const bool on = idx < n, muok = idx == proc.muokattavaTila();
    if (idx > n) { g.setColour (p.dim.withAlpha (0.3f)); g.drawRoundedRectangle (r, 3, 1); return; }
    const float w = on ? jmax (0.0f, 1.0f - std::abs (proc.morf * (float) (n - 1) - (float) idx)) : 0.0f;
    g.setColour (ui::panelOf (p)); g.fillRoundedRectangle (r, 3); g.setColour (p.mid.withAlpha (0.85f)); g.fillRoundedRectangle (r.withTop (r.getBottom() - r.getHeight() * w), 3);
    g.setColour (muok ? p.bright : p.dim); g.drawRoundedRectangle (r, 3, muok ? 2.0f : 1.0f); g.setColour (w > 0.55f ? p.bg : on ? p.bright : p.mid); g.setFont (ui::mono (14.0f, true)); g.drawText (on ? String (idx + 1) : String ("+"), r, Justification::centred, false);
}
void TilaNappi::mouseDown (const MouseEvent& e)
{
    if (idx > proc.tilat().n) return;
    if (! e.mods.isPopupMenu() || idx == proc.tilat().n) { proc.valitseTila (idx); return; }
    PopupMenu m, k; m.addItem (1, u8 ("Arvo muunnelma tähän")); for (int i = 0; i < proc.tilat().n; ++i) if (i != idx) k.addItem (10 + i, "Tilasta " + String (i + 1));
    m.addSubMenu (u8 ("Kopioi tähän"), k, proc.tilat().n > 1); m.addItem (2, "Poista tila", proc.tilat().n > 1);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = Component::SafePointer<TilaNappi> (this)] (int x)
    {
        if (safe == nullptr || x == 0) return; auto& q = safe->proc; const int i = safe->idx;
        if (x == 1) { q.valitseTila (i); q.muunna(); } else if (x == 2) q.poistaTila (i); else if (x - 10 < q.tilat().n) { const auto lahde = q.tilat().k[(size_t) (x - 10)]; q.valitseTila (i); q.talletaPalautus(); q.setKuvio (lahde); }
    });
}

// ===============================================================================================================
void Kehat::paint (Graphics& g)
{
    const float r = (float) getHeight() * 0.30f, cx = (float) getWidth() * 0.5f, cy = (float) getHeight() * 0.5f; Path c[3];
    // A ylävasemmalla, B yläoikealla, C alhaalla
    static const float kulma[3] = { -1.047f, 1.047f, MathConstants<float>::pi };
    for (int i = 0; i < 3; ++i) c[i].addEllipse (Rectangle<float> (2 * r, 2 * r).withCentre ({ cx + 0.6f * r * std::sin (kulma[i]), cy - 0.6f * r * std::cos (kulma[i]) }));
    for (int i = 0; i < 3; ++i) if (osuma[(size_t) i] > 0.02f && parit[(size_t) i].first != parit[(size_t) i].second)
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (c[parit[(size_t) i].first]); g.reduceClipRegion (c[parit[(size_t) i].second]); g.fillAll (ui::area (4).bright.withAlpha (jmin (1.0f, osuma[(size_t) i]))); }
    for (int i = 0; i < 3; ++i) { const auto p = ui::area (i); g.setColour (p.mid.withAlpha (0.10f + 0.45f * jmin (1.0f, taso[(size_t) i]))); g.fillPath (c[i]); g.setColour (p.mid); g.strokePath (c[i], PathStrokeType (1.6f)); }
}

// ===============================================================================================================
void KohtausEditor::nuppi (const String& id, const String& nimi, const String& ohje, int area, int sv)
{
    auto k = std::make_unique<Nuppi>(); k->sivu = sv; k->s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); k->s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k->s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true); k->s.setTooltip (ohje); ui::setArea (k->s, area); ui::setArea (k->l, area);
    k->l.setText (nimi, dontSendNotification); k->l.setJustificationType (Justification::centred); k->l.setFont (ui::mono (12.5f, sv == 0)); k->l.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->s); addAndMakeVisible (k->l); k->a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->s);
    k->s.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue())); nupit[id] = std::move (k);
}
void KohtausEditor::valinta (const String& id, const String& nimi, const String& ohje, int area, int sv, bool nuolet)
{
    auto k = std::make_unique<Valinta>(); k->sivu = sv; k->nuolet = nuolet; auto* pr = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id)); k->b.addItemList (pr->choices, 1); k->b.setTooltip (ohje);
    k->l.setText (nimi, dontSendNotification); k->l.setFont (ui::mono (11.5f)); for (auto* c : std::initializer_list<Component*> { &k->b, &k->l, &k->e, &k->t }) ui::setArea (*c, area); addAndMakeVisible (k->b); addAndMakeVisible (k->l);
    if (nuolet) { k->e.setButtonText (u8 ("\xe2\x97\x80")); k->t.setButtonText (u8 ("\xe2\x96\xb6")); auto* b = &k->b; auto mv = [b] (int d) { const int n = b->getNumItems(); b->setSelectedItemIndex ((b->getSelectedItemIndex() + d + n) % n); }; k->e.onClick = [mv] { mv (-1); }; k->t.onClick = [mv] { mv (1); }; addAndMakeVisible (k->e); addAndMakeVisible (k->t); }
    k->a = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, k->b); valinnat[id] = std::move (k);
}
void KohtausEditor::kytkin (const String& id, const String& nimi, const String& ohje, int area, int sv)
{ auto k = std::make_unique<Kytkin>(); k->sivu = sv; k->b.setButtonText (nimi); k->b.setClickingTogglesState (true); k->b.setTooltip (ohje); ui::setArea (k->b, area); addAndMakeVisible (k->b); k->a = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, k->b); kytkimet[id] = std::move (k); }
void KohtausEditor::ryhma (GroupComponent& g, const String& t, int area, int sv) { g.setText (t); ui::setArea (g, area); addAndMakeVisible (g); g.toBack(); ryhmat[&g] = sv; }
void KohtausEditor::pane (const String& id, int x, int y, int k) { auto& n = *nupit.at (id); n.s.setBounds (x, y, k, k); n.l.setBounds (x - 14, y + k - 1, k + 28, 16); }
void KohtausEditor::paneV (const String& id, int x, int y, int w)
{ auto& v = *valinnat.at (id); int y0 = y; if (v.l.getText().isNotEmpty()) { v.l.setBounds (x - 4, y, w, 15); y0 += 15; } if (v.nuolet) { v.e.setBounds (x, y0, 24, 24); v.t.setBounds (x + w - 24, y0, 24, 24); v.b.setBounds (x + 26, y0, w - 52, 24); } else v.b.setBounds (x, y0, w, 24); }

KohtausEditor::KohtausEditor (KohtausProcessor& p) : AudioProcessorEditor (p), proc (p), koskettimet (p.nappaimet, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look); addAndMakeVisible (kehat);
    // yläpalkki
    for (int i = 0; i < proc.getNumPrograms(); ++i) preset.addItem (String (i + 1).paddedLeft ('0', 2) + " " + proc.getProgramName (i), i + 1);
    auto lataa = [this] (int i) { const int n = proc.getNumPrograms(); proc.talletaPalautus(); proc.setCurrentProgram ((i + n) % n); };
    preset.onChange = [this, lataa] { if (preset.getSelectedItemIndex() >= 0) lataa (preset.getSelectedItemIndex()); };
    preset.setTooltip ("Presetti. PALAA-nappi tuo takaisin sen, mitä ehdit muokata."); pEd.setButtonText (u8 ("\xe2\x97\x80")); pSe.setButtonText (u8 ("\xe2\x96\xb6")); pEd.onClick = [this, lataa] { lataa (proc.getCurrentProgram() - 1); }; pSe.onClick = [this, lataa] { lataa (proc.getCurrentProgram() + 1); };
    arpa.setButtonText ("ARVO"); arpa.setTooltip (u8 ("Arpoo uuden kohtauksen musikaalisilla säännöillä: A pitää pohjan, B kuljettaa melodiaa, C on harva ja outo.\nLukitse oikealta ne osat, jotka haluat pitää."));
    arpa.onClick = [this] { proc.arvo ({ lukot[0].getToggleState(), lukot[1].getToggleState(), lukot[2].getToggleState(), lukot[3].getToggleState() }, padi.getToggleState(), lukot[4].getToggleState()); };
    padi.setButtonText ("ARVO PADEJA"); padi.setClickingTogglesState (true); padi.setTooltip (u8 ("Päällä: ARVO tekee hitaasti vaeltavia, ristihäivytettyjä padeja. Pois: rytmisiä kohtauksia.")); ui::setArea (padi, 4); addAndMakeVisible (padi);
    undo.setButtonText ("PALAA"); undo.setTooltip (u8 ("Peruu viimeisen arvonnan, presetin vaihdon tai kuvion muokkauksen (30 askelta).")); undo.onClick = [this] { proc.palauta(); };
    static const char* LN[5] = { "RYTMI", "SÄVELET", "ÄÄNET", "KOHTAAMISET", "EFEKTIT" }; lukkoOtsikko.setText ("PIDÄ:", dontSendNotification); lukkoOtsikko.setText (u8 ("PIDÄ:"), dontSendNotification); lukkoOtsikko.setFont (ui::mono (12.0f, true)); addAndMakeVisible (lukkoOtsikko);
    for (int i = 0; i < 5; ++i) { lukot[i].setButtonText (u8 (LN[i])); lukot[i].setClickingTogglesState (true); lukot[i].setTooltip (u8 ("Päällä: ARVO ei koske tähän osaan.")); ui::setArea (lukot[i], 3); addAndMakeVisible (lukot[i]); }
    for (int i = 0; i < ui::numThemes(); ++i) teemaBox.addItem (ui::themeName (i), i + 1); teemaBox.setSelectedItemIndex (ui::theme(), dontSendNotification); teemaBox.onChange = [this] { ui::setTheme (teemaBox.getSelectedItemIndex()); teema(); };
    for (auto* c : std::initializer_list<Component*> { &preset, &pEd, &pSe, &arpa, &undo, &teemaBox }) addAndMakeVisible (*c); ui::setArea (arpa, 4);
    sivut[0].setButtonText ("SOITTO"); sivut[1].setButtonText (u8 ("ÄÄNET")); sivut[2].setButtonText ("EFEKTIT"); addChildComponent (efektit); efektit.asetaFontti (ui::mono (12.0f)); efektit.ennenMuutosta = [this] { proc.talletaPalautus(); }; for (int i = 0; i < 3; ++i) { sivut[i].onClick = [this, i] { sivu (i == 2 ? 3 : i); }; addAndMakeVisible (sivut[i]); }

    // makrot
    ryhma (gMakrot, "MAKROT", 3, 0); ryhma (gMuisti, "MUISTI", 5, 0);
    nuppi ("m_tih", "TIHEYS", u8 ("Kuinka moni askel soi. Keskellä = kuvio sellaisena kuin se on kirjoitettu. Alaspäin jäävät vain tärkeimmät iskut, ylöspäin tauot täyttyvät hiljaisilla haamunuoteilla."), 3, 0);
    nuppi ("m_vai", "VAIHE", u8 ("Kuinka kauas kaistat ajautuvat toisistaan, kun niiden pituudet eroavat. 1, 2 tai 4 ta = kaikki palaavat alkuun näin monen tahdin välein. Vapaa = koko jakson ajan. +1 ja +2 = B ja C siirtyvät lisäksi joka tahdissa eri suuntiin."), 3, 0);
    nuppi ("m_koh", "KOHTAAMISET", u8 ("Kuinka rajusti äänet muuttavat toisiaan, kun ne soivat yhtä aikaa. 0 = eivät lainkaan, 50 = kuten alla on säädetty."), 3, 0);
    nuppi ("m_sul", "SULAMINEN", u8 ("Terävistä askelista kohti padia: nuotit pitenevät, limittyvät ja syttyvät pehmeämmin."), 3, 0);
    nuppi ("m_vil", "VILLIYS", u8 ("Kuinka usein sävel karkaa kuviosta. Pysyy soinnussa tai asteikossa noin 75:een asti, sen jälkeen puolisävelaskelia. Samat karkaamiset toistuvat joka jaksossa."), 3, 0);
    nuppi ("m_kir", "KIRKKAUS", u8 ("Kaikkien äänten sävy yhtä aikaa."), 3, 0);
    nuppi ("m_mor", "MORFAUS", u8 ("Rytmi muuttuu tilasta 1 kohti viimeistä: iskut vaihtavat kuviota yksi kerrallaan, heikot tahdinosat ensin ja ykkönen viimeisenä.\nModulaatiopyörä vie tästä kohdasta viimeiseen tilaan. Tilat ovat rivinappien oikealla puolella."), 1, 0);
    nuppi ("mem", u8 ("KERTYMÄ"), u8 ("Jokainen kohtaaminen jättää jäljen, ja vaikutus kasvaa jakson edetessä. Jakson vaihtuessa kaikki alkaa alusta, joten jokainen kierros on samanlainen. 0 = pois."), 5, 0);
    kytkin ("freeze", u8 ("JÄÄDYTÄ"), u8 ("Pysäyttää kertymän tähän hetkeen. Jäätynyt tila tallentuu projektiin."), 5, 0);

    // kaistat
    ryhma (gKaistat, "KAISTAT", 0, 0); static const char* RN[6] = { "ISKU", "SÄVEL", "ÄÄNI", "SÄVY", "PITUUS", "MUOTO" };
    static const char* RO[6] = { "Iskut. Klikkaa päälle ja pois, vedä sivulle maalataksesi, vedä pystyyn voimakkuutta varten. Vaihto + klikkaus = aksentti.", "Sävel asteina soitetusta nuotista: soinnun tai asteikon säveliä pitkin (ÄÄNET-sivu). Vedä pystyyn.",
                                 "Aaltosekvenssi: askel voi käyttää eri äänilähdettä kuin soittaja muuten. Klikkaa ja valitse.", "Tummempi tai kirkkaampi askel. Vedä pystyyn.", "Nuotin pituus askelina. Pidemmät nuotit kohtaavat useammin. Ei vaikuta, kun soittajan Häivytys on päällä.", "Aaltomuodon siirto askeleittain. Yhdessä Häivytyksen kanssa tästä syntyy vaeltava aaltosekvenssi. Vedä pystyyn." };
    for (int i = 0; i < 6; ++i) { rivit[i].setButtonText (u8 (RN[i])); rivit[i].setTooltip (u8 (RO[i]) + u8 ("\nJokaisella rivillä on oma pituutensa: vedä rivin päässä olevaa pystypalkkia.")); rivit[i].onClick = [this, i] { setRivi (i); }; ui::setArea (rivit[i], 3); addAndMakeVisible (rivit[i]); }
    tilaOtsikko.setText ("TILAT", dontSendNotification); tilaOtsikko.setFont (ui::mono (12.5f, true)); ui::setArea (tilaOtsikko, 1); addAndMakeVisible (tilaOtsikko);
    for (int i = 0; i < ko::kTiloja; ++i) { tilat[i] = std::make_unique<TilaNappi> (proc, i); ui::setArea (*tilat[i], 1); tilat[i]->setTooltip (u8 ("Kuvion tila. Klikkaus valitsee muokattavaksi ja siirtää MORFAUKSEN siihen, + tekee uuden tilan muunnelmana nykyisestä. Oikea nappi: arvo, kopioi tai poista.")); addAndMakeVisible (*tilat[i]); }
    muunna.setButtonText ("MUUNNA"); muunna.setTooltip (u8 ("Arpoo muokattavaan tilaan uuden rytmin samoista aineksista. Äänet säilyvät.")); muunna.onClick = [this] { proc.muunna(); }; ui::setArea (muunna, 1); addAndMakeVisible (muunna);
    for (int s = 0; s < 3; ++s)
    {
        const String id = "p" + String (s + 1) + "_"; const String nimi = String::charToString ((juce_wchar) ('A' + s));
        kirjain[s].setText (nimi, dontSendNotification); kirjain[s].setFont (ui::title (46.0f)); kirjain[s].setJustificationType (Justification::centred); ui::setArea (kirjain[s], s); addAndMakeVisible (kirjain[s]);
        valinta (id + "src", "", u8 ("Soittajan äänilähde. Oma = vedä äänitiedosto ikkunaan soittajan kohdalle."), s, 2, true); valinta (id + "div", "", u8 ("Askeleen pituus."), s, 0);
        kytkin (id + "mut", "M", u8 ("Mykistä soittaja. Mykistetty soittaja muuttaa silti muita: siitä tulee näkymätön modulaattori."), s, 2);
        askeleet[s] = std::make_unique<Askeleet> (proc, s); ui::setArea (*askeleet[s], s); addAndMakeVisible (*askeleet[s]);

        ryhma (gSoittaja[s], "SOITTAJA " + nimi, s, 1); valinta (id + "soi", "Soittaa", u8 ("Mitä soittaja tekee pitämilläsi nuoteilla: koko soinnun, yhden kerrallaan, matalimman tai ylimmän."), s, 1);
        nuppi (id + "sav", u8 ("Sävy"), u8 ("Tummasta kirkkaaseen."), s, 1); nuppi (id + "muo", "Muoto", "", s, 1); nuppi (id + "att", "Syttyminen", u8 ("Pehmeä alku."), s, 1); nuppi (id + "dec", u8 ("Häntä"), u8 ("Kuinka nopeasti ääni vaimenee. Ääripäässä se soi koko askeleen pituuden täydellä voimalla."), s, 1);
        nuppi (id + "okt", "Oktaavi", "Oktaavisiirto.", s, 1); nuppi (id + "lvl", "Taso", u8 ("Voimakkuus kohtaamisten jälkeen: hiljainenkin soittaja muuttaa muita täydellä voimalla."), s, 1); nuppi (id + "pan", "Pan", "Paikka stereokuvassa.", s, 1); nuppi (id + "hai", u8 ("Häivytys"), u8 ("Aaltosekvenssi: jokainen askel häipyy seuraavaan sen sijaan, että se alkaisi alusta. 100 = koko askeleen mittainen ristihäivytys. Pois = tavalliset iskut."), s, 1); nuppi (id + "til", "Tila", u8 ("Kuinka paljon ääntä menee EFEKTIT-sivun viiveeseen ja kaikuun."), s, 1);
        omaNappi[s].setTooltip (u8 ("Lataa oma ääni (WAV, AIFF, FLAC, OGG, MP3; 6 s) tai vedä se tähän. Sävelkorkeus tunnistetaan, ja ääni tallentuu projektiin.")); ui::setArea (omaNappi[s], s); addAndMakeVisible (omaNappi[s]);
        omaNappi[s].onClick = [this, s] { valitsija = std::make_unique<FileChooser> (u8 ("Valitse ääni"), File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"); valitsija->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, s] (const FileChooser& c) { String v; if (c.getResult().existsAsFile() && ! proc.lataaOma (s, c.getResult(), v)) { viesti.setText (v, dontSendNotification); viestiAika = 120; } }); };

        // kohtaamiset lauseina
        const String r = "r" + String (s + 1) + "_"; ryhma (gSuhde[s], "KOHTAAMINEN " + String (s + 1), 4, 0);
        valinta (r + "kun", "", u8 ("Tämä soittaja muuttaa toista."), 4, 0); valinta (r + "koh", "", u8 ("Tämä soittaja muuttuu. Voi olla sama kuin muuttaja: silloin ääni syö itseään."), 4, 0);
        valinta (r + "tek", "", u8 ("Mitä tapahtuu, kun molemmat soivat yhtä aikaa:\nmurisee = toinen ääni moduloi vaihetta (FM)\npuhuu = vokooderi, kohde puhuu toisen äänellä\njäätyy = kohde jää silmukaksi toisen soittajan sävelessä\nväistää = kohde vaimenee\ntarttuu = sävel liukuu toisen säveleen\nsoi = kohde näppäilee toisen säveleen viritettyjä kieliä\ntaittuu = aaltotaittaja\nkaikuu = kohde heitetään kaikuun\nmurenee = bitit ja näytetaajuus putoavat\nkimpoaa = nuotti toistuu nopeasti"), 4, 0, true);
        nuppi (r + "maa", "", u8 ("Kuinka paljon. 0 = tämä kohtaaminen ei ole käytössä."), 4, 0);
        for (int w = 0; w < 2; ++w) { sanat[s][w].setText (w == 0 ? "Kun" : "soi,", dontSendNotification); sanat[s][w].setFont (ui::mono (15.0f, true)); ui::setArea (sanat[s][w], 4); addAndMakeVisible (sanat[s][w]); }
    }
    // harmonia, aika ja tila
    ryhma (gHarmonia, u8 ("SÄVELET"), 3, 1); ryhma (gAika, "AIKA", 4, 1); ryhma (gTila, u8 ("LÄHTÖ"), 5, 1); ryhma (gVektori, "VEKTORI", 3, 1); ui::setArea (vektori, 3); vektori.setTooltip (u8 ("Soittajien tasapaino. Vedä radan keskipistettä, kaksoisklikkaus palauttaa keskelle. Rata kiertää tempossa ja on joka kierroksella sama.")); addAndMakeVisible (vektori);
    nuppi ("vmaa", u8 ("Määrä"), u8 ("Kuinka paljon vektori vaikuttaa soittajien tasoihin. 0 = pois."), 3, 1); nuppi ("vkoko", "Koko", "Radan koko.", 3, 1); valinta ("vrata", "Rata", "Pisteen reitti.", 3, 1); valinta ("vaika", "Kierros", u8 ("Yhden kierroksen kesto."), 3, 1);
    for (auto& u : uusi) addAndMakeVisible (u);
    valinta ("key", u8 ("Sävellaji"), "Asteikon perussävel.", 3, 1); valinta ("scale", "Asteikko", u8 ("Fryyginen dominantti on klassinen goa-asteikko."), 3, 1); valinta ("walk", "Asteet kulkevat", u8 ("Soinnun säveliä = kaistan asteet liikkuvat vain pitämiesi nuottien välillä. Yhdestä koskettimesta tulee kolmisointu asteikosta. Asteikkoa = kaikki asteikon sävelet."), 3, 1);
    valinta ("cycle", "Jakso", u8 ("Näin usein kaikki alkaa alusta: kaistat, kertymä ja villiyden arpa."), 4, 1); nuppi ("swing", "Swing", u8 ("Siirtää joka toista kuudestoistaosaa."), 4, 1); kytkin ("sync", "ALKAA NUOTISTA", u8 ("Pois = kulkee biisin kellossa, joten myöhässä soitettu sointu liittyy samaan kuvioon. Päällä = sekvenssi alkaa aina ensimmäisestä nuotista."), 4, 1);
    nuppi ("gain", u8 ("Lähtö"), u8 ("Kokonaistaso. Perässä on limitteri."), 5, 1);
    kytkin ("latch", "PITO", u8 ("Sointu jää soimaan, kun nostat sormet. Uusi sointu korvaa vanhan."), 5, 9);
    viesti.setFont (ui::mono (12.0f)); addAndMakeVisible (viesti); koskettimet.setAvailableRange (36, 96); koskettimet.setLowestVisibleKey (36); koskettimet.setKeyPressBaseOctave (4); addAndMakeVisible (koskettimet);
    setSize (1120, 740); setRivi (0); sivu (0); teema(); startTimerHz (30);
}
KohtausEditor::~KohtausEditor() { setLookAndFeel (nullptr); }
void KohtausEditor::teema()
{
    look.refresh(); sendLookAndFeelChange(); for (auto* c : getChildren()) if (auto* l = dynamic_cast<Label*> (c)) l->setColour (Label::textColourId, ui::palOf (*l).mid); for (auto* c : efektit.getChildren()) if (auto* l = dynamic_cast<Label*> (c)) l->setColour (Label::textColourId, ui::palOf (*l).mid);
    const auto p = ui::base(); koskettimet.setColour (MidiKeyboardComponent::whiteNoteColourId, p.mid.interpolatedWith (Colours::white, 0.35f)); koskettimet.setColour (MidiKeyboardComponent::blackNoteColourId, p.bg.interpolatedWith (p.dim, 0.3f)); koskettimet.setColour (MidiKeyboardComponent::keyDownOverlayColourId, ui::area (0).mid); koskettimet.setColour (MidiKeyboardComponent::keySeparatorLineColourId, p.dim); koskettimet.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack); koskettimet.setColour (MidiKeyboardComponent::textLabelColourId, p.bg); repaint();
}
void KohtausEditor::setRivi (int r) { for (int i = 0; i < 6; ++i) rivit[i].setToggleState (i == r, dontSendNotification); for (auto& a : askeleet) if (a) a->setRivi (r); }
void KohtausEditor::sivu (int s)
{
    nyt = s; auto n = [s] (int x) { return x == s || (x == 2 && s < 2) || x == 9; }; for (int i = 0; i < 3; ++i) sivut[i].setToggleState ((i == 2 ? 3 : i) == s, dontSendNotification); efektit.setVisible (s == 3);
    for (auto& k : nupit) { k.second->s.setVisible (n (k.second->sivu)); k.second->l.setVisible (n (k.second->sivu)); }
    for (auto& k : valinnat) for (auto* c : std::initializer_list<Component*> { &k.second->b, &k.second->l, &k.second->e, &k.second->t }) c->setVisible (n (k.second->sivu));
    for (auto& k : kytkimet) k.second->b.setVisible (n (k.second->sivu)); for (auto& g : ryhmat) g.first->setVisible (n (g.second));
    for (int i = 0; i < 3; ++i) { askeleet[i]->setVisible (s == 0); kirjain[i].setVisible (s == 0); omaNappi[i].setVisible (s == 1); for (auto& w : sanat[i]) w.setVisible (s == 0); } for (auto& r : rivit) r.setVisible (s == 0); vektori.setVisible (s == 1); for (int i = 0; i < 11; ++i) uusi[i].setVisible (i == 0 || i > 8 ? true : i == 6 ? false : i == 1 || i > 6 ? s == 0 : s == 1); for (auto& t : tilat) t->setVisible (s == 0); tilaOtsikko.setVisible (s == 0); muunna.setVisible (s == 0); resized(); repaint();
}
void KohtausEditor::paint (Graphics& g)
{
    g.fillAll (ui::base().bg); g.setColour (ui::base().bright); g.setFont (ui::title (40.0f)); g.drawText ("KOHTAUS", 74, 4, 140, 42, Justification::centredLeft, false);
    g.setColour (ui::base().dim); g.setFont (ui::mono (10.5f)); g.drawText ("v" KO_VERSION, 194, 24, 60, 14, Justification::centredLeft, false);
    if (nyt == 0) for (int i = 0; i < 3; ++i)      // kertymä palkkina kohtaamisen alla ja välähdys
    {
        const auto b = gSuhde[i].getBounds().toFloat(); const auto p = ui::area (4); if (valo[(size_t) i] > 0.02f) { g.setColour (p.mid.withAlpha (0.35f * valo[(size_t) i])); g.fillRoundedRectangle (b.reduced (3), 5.0f); }
        if (proc.apvts.getRawParameterValue ("mem")->load() < 0.005f) continue;
        const auto q = Rectangle<float> (b.getX() + 18, b.getBottom() - 17, b.getWidth() - 112, 4); g.setColour (p.dim); g.fillRoundedRectangle (q, 2); g.setColour (ui::area (5).mid); g.fillRoundedRectangle (q.withWidth (q.getWidth() * jlimit (0.0f, 1.0f, proc.muisti[(size_t) i] / 12.0f)), 2);
    }
}
void KohtausEditor::resized()
{
    if (askeleet[2] == nullptr) return;
    kehat.setBounds (10, 2, 60, 46); pEd.setBounds (252, 12, 24, 26); preset.setBounds (278, 12, 206, 26); pSe.setBounds (486, 12, 24, 26); undo.setBounds (518, 12, 62, 26); arpa.setBounds (592, 12, 72, 26);
    lukkoOtsikko.setBounds (668, 12, 48, 26); { const int w[4] = { 54, 66, 54, 98 }; int x = 716; lukot[4].setBounds (716 + 232, 54, 62, 22); uusi[10].at (1016, 59); for (int i = 0; i < 4; ++i) { lukot[i].setBounds (x, 14, w[i], 22); x += w[i] + 4; } } teemaBox.setBounds (1010, 12, 100, 26);
    sivut[0].setBounds (12, 54, 110, 24); sivut[1].setBounds (126, 54, 110, 24); sivut[2].setBounds (240, 54, 110, 24); uusi[9].at (354, 59); viesti.setBounds (390, 54, 196, 24); efektit.setBounds (8, 86, 1104, 582); padi.setBounds (592, 54, 120, 24); uusi[0].at (716, 59);
    koskettimet.setBounds (88, 676, 1020, 56); koskettimet.setKeyWidth (1020.0f / 36.0f); kytkimet.at ("latch")->b.setBounds (12, 676, 68, 56);
    if (nyt == 0)
    {
        gMakrot.setBounds (8, 82, 924, 128); int x = 36; for (auto id : { "m_mor", "m_tih", "m_vai", "m_koh", "m_sul", "m_vil", "m_kir" }) { pane (id, x, 102, 82); x += 128; } uusi[7].at (112, 98);
        gMuisti.setBounds (936, 82, 176, 128); pane ("mem", 954, 108, 66); kytkimet.at ("freeze")->b.setBounds (1028, 128, 72, 28);
        gKaistat.setBounds (8, 212, 1104, 332); for (int i = 0; i < 6; ++i) rivit[i].setBounds (208 + i * 78, 230, 74, 24); uusi[1].at (678, 236); tilaOtsikko.setBounds (738, 230, 50, 24); for (int i = 0; i < ko::kTiloja; ++i) tilat[i]->setBounds (790 + i * 42, 228, 38, 28); muunna.setBounds (964, 230, 76, 24); uusi[8].at (1046, 236);
        for (int s = 0; s < 3; ++s)
        {
            const int y = 260 + s * 92; const String id = "p" + String (s + 1) + "_"; kirjain[s].setBounds (16, y, 34, 46); kytkimet.at (id + "mut")->b.setBounds (22, y + 50, 24, 24);
            paneV (id + "src", 50, y + 12, 152); paneV (id + "div", 76, y + 42, 100); askeleet[s]->setBounds (208, y, 892, 84);
        }
        for (int i = 0; i < 3; ++i)
        {
            const int x0 = 8 + i * 370; const String r = "r" + String (i + 1) + "_"; gSuhde[i].setBounds (x0, 548, 366, 122); sanat[i][0].setBounds (x0 + 14, 572, 40, 24); valinnat.at (r + "kun")->b.setBounds (x0 + 54, 572, 50, 24); sanat[i][1].setBounds (x0 + 106, 572, 48, 24);
            valinnat.at (r + "koh")->b.setBounds (x0 + 18, 606, 50, 24); paneV (r + "tek", x0 + 76, 606, 190); pane (r + "maa", x0 + 282, 572, 68);
        }
    }
    else if (nyt == 1)
    {
        for (int s = 0; s < 3; ++s)
        {
            const int x = 8 + s * 370; const String id = "p" + String (s + 1) + "_"; gSoittaja[s].setBounds (x, 86, 366, 318); paneV (id + "src", x + 18, 112, 180); kytkimet.at (id + "mut")->b.setBounds (x + 206, 112, 28, 24); paneV (id + "soi", x + 244, 97, 106); omaNappi[s].setBounds (x + 18, 146, 332, 24);
            int k = 0; for (auto n : { "sav", "muo", "att", "dec", "hai", "okt", "lvl", "pan", "til" }) { pane (id + n, x + (k < 5 ? 16 + k * 68 : 34 + (k - 5) * 78), k < 5 ? 184 : 288, 62); ++k; } uusi[2 + s].at (x + 303, 176);
        }
gHarmonia.setBounds (8, 408, 216, 260); paneV ("key", 24, 436, 90); paneV ("scale", 24, 488, 184); paneV ("walk", 24, 540, 184);
        gAika.setBounds (228, 408, 164, 260); paneV ("cycle", 244, 436, 130); pane ("swing", 276, 496, 66); kytkimet.at ("sync")->b.setBounds (244, 606, 132, 26);
gVektori.setBounds (396, 408, 500, 260); uusi[5].at (480, 410); vektori.setBounds (420, 430, 250, 228); paneV ("vrata", 700, 436, 170); paneV ("vaika", 700, 488, 170); pane ("vmaa", 706, 552, 72); pane ("vkoko", 796, 552, 72);
        gTila.setBounds (900, 408, 212, 260); pane ("gain", 950, 472, 110);
    }
}
void KohtausEditor::filesDropped (const StringArray& f, int x, int y)
{ const int s = nyt == 0 ? jlimit (0, 2, (y - 260) / 92) : jlimit (0, 2, (x - 8) / 370); String v; if (! f.isEmpty() && ! proc.lataaOma (s, File (f[0]), v)) viesti.setText (v, dontSendNotification); else viesti.setText ("", dontSendNotification); viestiAika = 120; }
void KohtausEditor::timerCallback()
{
    const long t = proc.tikki; bool pain[3] { false, false, false };
    for (int i = 0; i < 3; ++i)
    {
        const String r = "r" + String (i + 1) + "_"; const int a = (int) proc.apvts.getRawParameterValue (r + "kun")->load(), b = (int) proc.apvts.getRawParameterValue (r + "koh")->load(); const bool on = proc.apvts.getRawParameterValue (r + "maa")->load() > 0.001f;
        const int o = proc.osumia[(size_t) i]; const bool uusi = o != osumat[(size_t) i] && on; osumat[(size_t) i] = o; const float ennen = valo[(size_t) i]; valo[(size_t) i] = uusi ? 1.0f : jmax (ennen * 0.84f, proc.portti[(size_t) i] && on ? 0.35f : 0.0f);
        if (uusi) pain[a] = pain[b] = true; kehat.parit[(size_t) i] = { a, b }; kehat.osuma[(size_t) i] = valo[(size_t) i]; kehat.taso[(size_t) i] = proc.taso[(size_t) i] * 2.2f;
        if (nyt == 0 && (std::abs (ennen - valo[(size_t) i]) > 0.01f || t >= 0)) repaint (gSuhde[i].getBounds());
        for (auto* c : std::initializer_list<Component*> { &valinnat.at (r + "kun")->b, &valinnat.at (r + "koh")->b, &valinnat.at (r + "tek")->b }) c->setAlpha (on ? 1.0f : 0.5f);
    }
    if (nyt == 1) vektori.repaint(); kehat.repaint(); if (nyt == 0) for (auto& t : tilat) t->repaint(); if (nyt == 0) for (int s = 0; s < 3; ++s) askeleet[s]->poll (t, pain[s]);
    undo.setEnabled (proc.voiPalauttaa()); if (viestiAika > 0 && --viestiAika == 0) viesti.setText ("", dontSendNotification);
    for (int s = 0; s < 3; ++s) { const auto n = proc.omaNimi (s); omaNappi[s].setButtonText (n.isEmpty() ? u8 ("lataa oma ääni...") : "oma: " + n); const int l = (int) proc.apvts.getRawParameterValue ("p" + String (s + 1) + "_src")->load(); nupit.at ("p" + String (s + 1) + "_muo")->s.setTooltip (u8 (ko::lahdeNimi (l)) + ": " + u8 (ko::muotoOhje (l))); }
    if (proc.muutos != muutos) { muutos = proc.muutos; preset.setSelectedItemIndex (proc.getCurrentProgram(), dontSendNotification); for (auto& a : askeleet) a->repaint(); }
}
