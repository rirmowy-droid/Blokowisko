#include "FxEditor.h"

namespace ui
{
const juce::Colour bg     { 0xff1b1c1e };
const juce::Colour panel  { 0xff27282b };
const juce::Colour cell   { 0xff34363a };
const juce::Colour cellB  { 0xff3e4045 };
const juce::Colour paper  { 0xffe9e4d8 };
const juce::Colour dim    { 0xff9a968c };
const juce::Colour rust   { 0xffd5462c };
}

FxEditor::FxEditor (FxProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    lnf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    lnf.setColour (juce::Slider::rotarySliderFillColourId, ui::rust);
    lnf.setColour (juce::Slider::thumbColourId, ui::paper);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::ComboBox::backgroundColourId, ui::cell);
    lnf.setColour (juce::ComboBox::outlineColourId, ui::cellB);
    lnf.setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::rust);
    lnf.setColour (juce::Label::textColourId, ui::paper);
    lnf.setColour (juce::ToggleButton::tickColourId, ui::rust);
    setLookAndFeel (&lnf);

    title.setText ("BLOKOWISKO FX", juce::dontSendNotification);
    title.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    addAndMakeVisible (title);

    {
        const auto& ps = blokfx::presets();
        auto* root = presetBox.getRootMenu();
        for (int r = 0; r < blokfx::kNumRegions; ++r)
        {
            juce::PopupMenu sub;
            for (int e = 0; e < 3; ++e)
            {
                sub.addSectionHeader (pl (blokfx::eraName (e)));
                for (size_t i = 0; i < ps.size(); ++i)
                    if (ps[i].region == r && ps[i].era == e && juce::String (ps[i].source) != "Master")
                        sub.addItem ((int) i + 1, pl (ps[i].source) + ": " + pl (ps[i].name));
            }
            root->addSubMenu (pl (blokfx::regionName (r)), sub);
        }
        juce::PopupMenu master;
        for (int e = 0; e < 3; ++e)
        {
            master.addSectionHeader (pl (blokfx::eraName (e)));
            for (size_t i = 0; i < ps.size(); ++i)
                if (ps[i].era == e && juce::String (ps[i].source) == "Master")
                    master.addItem ((int) i + 1, pl (ps[i].name));
        }
        root->addSubMenu (pl ("Master – na sumę miksu"), master);
    }
    presetBox.setTextWhenNothingSelected (pl ("Twoje ustawienie"));
    presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) { proc.applyPreset (presetBox.getSelectedId() - 1); updateHint(); } };
    addAndMakeVisible (presetBox);

    for (auto* b : { &oldBtn, &newBtn, &bandBtn })
    {
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::buttonColourId, ui::cell);
        b->setColour (juce::TextButton::buttonOnColourId, ui::rust);
        addAndMakeVisible (*b);
    }
    oldBtn.setTooltip (pl ("Brzmienie lat 1978–85 (zmierzone na Joy Division, Kino, Madame): więcej dołu i prezencji, jaśniejsza góra, szerokie stereo, pełna dynamika."));
    newBtn.setTooltip (pl ("Revival DIY / darkwave (zmierzone na Molchat Doma i Lebanon Hanover): ciemna góra, mniej subbasu, wąskie stereo, głośno i mocno ściśnięte."));
    bandBtn.setTooltip (pl ("Revival zespołowy (Fontaines D.C., IDLES, Interpol): pełne pasmo z odrobiną powietrza, delikatne klejenie 2:1. Na razie wg wskazówek mikserskich – bez pomiaru nagrań."));
    bandBtn.onClick = [this] { setEra (2); };
    oldBtn.onClick = [this] { setEra (0); };
    newBtn.onClick = [this] { setEra (1); };

    hint.setFont (juce::FontOptions (13.0f));
    hint.setColour (juce::Label::textColourId, ui::dim);
    hint.setJustificationType (juce::Justification::centredLeft);
    hint.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (hint);

    // wzmacniacz
    combo ("amp", "Model wzmacniacza. Jazz Chorus = czysty tranzystor jak JC-120, AC30 = dzwoniący środek, Twin = czysty Fender, Piec z PRL = brud, Bas lampowy = piec basowy, Konsoleta = prosto w stół.");
    cabAtt = std::make_unique<ButtonAtt> (proc.apvts, "cab", cab);
    cab.setTooltip (pl ("Symulacja głośnika. Wyłącz, jeśli za wtyczką masz własną kolumnę albo impuls."));
    addAndMakeVisible (cab);
    knob ("comp", "Kompresja", "Kompresor przed wzmacniaczem (jak kostka Dyna Comp): wyrównuje szarpanie i wydłuża dźwięk.");
    knob ("drive", "Gain", "Jak mocno sygnał wchodzi we wzmacniacz. Głośność jest wyrównywana automatycznie.");
    knob ("bass", "Bas", "Dół wzmacniacza (120 Hz).");
    knob ("mid", "Środek", "Środek (800 Hz). Post-punk lubi raczej więcej środka niż mniej.");
    knob ("treble", "Góra", "Góra (3 kHz) – szkło i dzwonienie.");
    knob ("lowcut", "Low cut", "Obcina dudnienie poniżej wybranej częstotliwości. Typowo: gitara 80–150 Hz, wokal 150–200 Hz, bas ok. 40 Hz.");
    // modulacja
    combo ("mod", "Chorus jak w JC-120, flanger (Electric Mistress), ensemble jak smyczki Solina, wibrato, flanger od uderzeń – przemiata przy każdym uderzeniu (Tempo = jak długo wraca) – albo chorus Juno (BBD): ciemny, szeroki, tryb I ok. 0,4 Hz, tryb II ok. 0,6 Hz.");
    knob ("modRate", "Tempo", "Szybkość modulacji.");
    knob ("modDepth", "Głębia", "Jak mocno faluje.");
    knob ("modMix", "Mix", "Ile efektu słychać.");
    // echo
    combo ("echoSync", "Echo w rytmie utworu (z tempa DAW) albo w milisekundach.");
    knob ("echoMs", "Czas", "Czas echa, gdy rytm ustawiony na „ms”. Kręcenie w trakcie daje taśmowy zjazd wysokości.");
    knob ("echoFb", "Powtórzenia", "Ile razy echo wraca. Powyżej 95% zaczyna się samo nakręcać jak Space Echo – uważaj na głośność.");
    knob ("echoWow", "Falowanie", "Wow i flutter taśmy: lekko pływająca wysokość powtórzeń.");
    knob ("echoTone", "Barwa", "Ciemne lub jasne powtórzenia.");
    knob ("echoMix", "Mix", "Głośność echa.");
    // przestrzen
    combo ("room", "Pokój: sucha, bliska przestrzeń. Płyta: klasyczny pogłos studia. Katedra: długi ogon. Sprężyna: krótki, „ćwierkający” pogłos jak w lampowych Fenderach.");
    knob ("roomSize", "Rozmiar", "Rozmiar i długość przestrzeni.");
    knob ("roomMix", "Mix", "Ile przestrzeni słychać.");
    knob ("micDist", "Mikrofon daleki", "Domieszka drugiego mikrofonu ok. metra od głośnika (jak SM57 przy kolumnie + U47 dalej u Mike'a Hedgesa). Pełniejsze, bardziej „pokojowe” brzmienie z lekkim filtrem grzebieniowym.");
    // wyjscie
    knob ("doubler", "Podwojenie", "Sztuczne podwojenie (ADT): druga kopia lekko opóźniona po bokach. Poszerza jak dwie nagrane ścieżki.");
    knob ("tape", "Taśma", "Ile taśmy: nasycenie, garb basu przy głowicy, utrata góry i lekkie pływanie (wow/flutter) zależnie od rodzaju taśmy.");
    // stol i tasma
    combo ("console", "Stół / przedwzmacniacz. Helios – stół ze Strawberry Studios, gdzie Hannett nagrał Joy Division. Neve 1073 – gruby środek. SSL 4000E – czysto i ciasno. Stół z PRL – węższe pasmo, szybciej się przesterowuje (przybliżenie). Czysto – jak nagrania prosto do DAW (Molchat Doma: FL Studio).");
    knob ("consDrive", "Nasycenie", "Jak mocno sygnał wchodzi w transformatory stołu.");
    combo ("tapeType", "Studio 2\" – zawodowa taśma, prawie przezroczysta. Szpulowiec – domowy/półzawodowy magnetofon (AnTrop, Tonpress). Kaseta – Portastudio, ciemniej i bardziej pływa. Kopia z kopii – magnitizdat: nagrania przegrywane z taśmy na taśmę.");
    knob ("hiss", "Szum", "Szum taśmy. Domyślnie wyłączony; presety go nie włączają.");
    knob ("out", "Głośność", "Głośność wyjścia. Na końcu działa ogranicznik, który chroni uszy.");

    setSize (1000, 724);
    updateHint();
    startTimerHz (10);
    timerCallback();
}

FxEditor::~FxEditor() { setLookAndFeel (nullptr); }

FxEditor::Knob* FxEditor::knob (const char* id, const char* label, const char* tip)
{
    auto k = std::make_unique<Knob>();
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    k->att = std::make_unique<SliderAtt> (proc.apvts, id, k->s);
    k->s.setTooltip (pl (tip));
    k->label.setText (pl (label), juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (k->s);
    addAndMakeVisible (k->label);
    auto* raw = k.get();
    knobs[id] = std::move (k);
    return raw;
}

juce::ComboBox* FxEditor::combo (const char* id, const char* tip)
{
    auto c = std::make_unique<juce::ComboBox>();
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        c->addItemList (prm->choices, 1);
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, id, *c));
    c->setTooltip (pl (tip));
    addAndMakeVisible (*c);
    auto* raw = c.get();
    combos[id] = std::move (c);
    return raw;
}

void FxEditor::setEra (int e)
{
    if (auto* q = proc.apvts.getParameter ("era")) q->setValueNotifyingHost (q->convertTo0to1 ((float) e));
}

void FxEditor::updateHint()
{
    const auto& ps = blokfx::presets();
    const int i = presetBox.getSelectedId() - 1;
    if (i >= 0 && i < (int) ps.size())
    {
        const auto& x = ps[(size_t) i];
        hint.setText (pl (blokfx::regionName (x.region)) + pl (" · ") + pl (blokfx::eraName (x.era)) + pl (" · ") + pl (x.source) + pl (" — ") + pl (x.hint), juce::dontSendNotification);
    }
    else hint.setText ({}, juce::dontSendNotification);
    lastPreset = proc.currentPreset;
}

void FxEditor::timerCallback()
{
    const int era = (int) proc.apvts.getRawParameterValue ("era")->load();
    if (era != lastEra)
    {
        lastEra = era;
        oldBtn.setToggleState (era == 0, juce::dontSendNotification);
        newBtn.setToggleState (era == 1, juce::dontSendNotification);
        bandBtn.setToggleState (era == 2, juce::dontSendNotification);
    }
    if (proc.currentPreset != lastPreset)
    {
        presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
        updateHint();
    }
}

void FxEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    for (const auto& pn : panels)
    {
        g.setColour (ui::panel);
        g.fillRoundedRectangle (pn.r.toFloat(), 8.0f);
        g.setColour (ui::rust);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (pn.title.toUpperCase(), pn.r.getX() + 12, pn.r.getY() + 6, pn.r.getWidth() - 24, 16, juce::Justification::left);
    }
}

void FxEditor::resized()
{
    title.setBounds (16, 10, 230, 36);
    presetBox.setBounds (250, 14, 290, 28);
    oldBtn.setBounds (550, 14, 110, 28);
    newBtn.setBounds (662, 14, 140, 28);
    bandBtn.setBounds (804, 14, 180, 28);
    hint.setBounds (16, 48, 976, 22);

    panels.clear();
    const int kw = 74, kh = 96;
    auto place = [this, kw, kh] (const char* id, int x, int y) {
        auto& k = *knobs.at (id);
        k.label.setBounds (x - 6, y, kw + 12, 16);
        k.s.setBounds (x, y + 16, kw, kh - 16);
    };

    // rzad 1
    panels.push_back ({ pl ("Wzmacniacz i kolumna"), { 8, 82, 492, 228 } });
    combos.at ("amp")->setBounds (22, 110, 300, 26);
    cab.setBounds (336, 110, 150, 26);
    int x = 22;
    for (auto* id : { "lowcut", "comp", "drive", "bass", "mid", "treble" }) { place (id, x, 154); x += 78; }

    panels.push_back ({ pl ("Modulacja"), { 508, 82, 268, 228 } });
    combos.at ("mod")->setBounds (522, 110, 240, 26);
    x = 522;
    for (auto* id : { "modRate", "modDepth", "modMix" }) { place (id, x, 154); x += 84; }

    panels.push_back ({ pl ("Wyjście"), { 784, 82, 208, 228 } });
    place ("doubler", 800, 114);
    place ("out", 896, 114);

    // rzad 2
    panels.push_back ({ pl ("Echo taśmowe"), { 8, 318, 560, 238 } });
    combos.at ("echoSync")->setBounds (22, 346, 200, 26);
    x = 22;
    for (auto* id : { "echoMs", "echoFb", "echoWow", "echoTone", "echoMix" }) { place (id, x, 394); x += 108; }

    panels.push_back ({ pl ("Przestrzeń"), { 576, 318, 416, 238 } });
    combos.at ("room")->setBounds (590, 346, 200, 26);
    place ("roomSize", 620, 394);
    place ("roomMix", 740, 394);
    place ("micDist", 870, 394);

    // rzad 3
    panels.push_back ({ pl ("Stół i taśma"), { 8, 564, 984, 152 } });
    combos.at ("console")->setBounds (22, 600, 220, 26);
    place ("consDrive", 260, 590);
    combos.at ("tapeType")->setBounds (380, 600, 220, 26);
    place ("tape", 620, 590);
    place ("hiss", 710, 590);
}
