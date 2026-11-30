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

    const auto& ps = blokfx::presets();
    std::string cat;
    for (size_t i = 0; i < ps.size(); ++i)
    {
        if (ps[i].category != std::string (cat)) { cat = ps[i].category; presetBox.addSectionHeading (pl (cat)); }
        presetBox.addItem (pl (ps[i].name), (int) i + 1);
    }
    presetBox.setTextWhenNothingSelected (pl ("Twoje ustawienie"));
    presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) { proc.applyPreset (presetBox.getSelectedId() - 1); updateHint(); } };
    addAndMakeVisible (presetBox);

    hint.setFont (juce::FontOptions (13.0f));
    hint.setColour (juce::Label::textColourId, ui::dim);
    hint.setJustificationType (juce::Justification::centredLeft);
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
    // modulacja
    combo ("mod", "Chorus jak w JC-120, flanger (Electric Mistress), ensemble jak smyczki Solina albo wibrato.");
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
    combo ("room", "Pokój: sucha, bliska przestrzeń. Płyta: klasyczny pogłos studia. Katedra: długi ogon.");
    knob ("roomSize", "Rozmiar", "Rozmiar i długość przestrzeni.");
    knob ("roomMix", "Mix", "Ile przestrzeni słychać.");
    // wyjscie
    knob ("doubler", "Podwojenie", "Sztuczne podwojenie (ADT): druga kopia lekko opóźniona po bokach. Poszerza jak dwie nagrane ścieżki.");
    knob ("tape", "Taśma", "Nasycenie i przyciemnienie magnetofonu na całości.");
    knob ("out", "Głośność", "Głośność wyjścia. Na końcu działa ogranicznik, który chroni uszy.");

    setSize (1000, 540);
    updateHint();
    startTimerHz (8);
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

void FxEditor::updateHint()
{
    const auto& ps = blokfx::presets();
    const int i = presetBox.getSelectedId() - 1;
    hint.setText (i >= 0 && i < (int) ps.size() ? pl (ps[(size_t) i].hint) : juce::String(), juce::dontSendNotification);
    lastPreset = proc.currentPreset;
}

void FxEditor::timerCallback()
{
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
    presetBox.setBounds (250, 14, 300, 28);
    hint.setBounds (562, 10, 426, 36);

    panels.clear();
    const int kw = 74, kh = 96;
    auto place = [this, kw, kh] (const char* id, int x, int y) {
        auto& k = *knobs.at (id);
        k.label.setBounds (x - 6, y, kw + 12, 16);
        k.s.setBounds (x, y + 16, kw, kh - 16);
    };

    // rzad 1
    panels.push_back ({ pl ("Wzmacniacz i kolumna"), { 8, 58, 492, 228 } });
    combos.at ("amp")->setBounds (22, 86, 300, 26);
    cab.setBounds (336, 86, 150, 26);
    int x = 22;
    for (auto* id : { "comp", "drive", "bass", "mid", "treble" }) { place (id, x, 130); x += 94; }

    panels.push_back ({ pl ("Modulacja"), { 508, 58, 268, 228 } });
    combos.at ("mod")->setBounds (522, 86, 240, 26);
    x = 522;
    for (auto* id : { "modRate", "modDepth", "modMix" }) { place (id, x, 130); x += 84; }

    panels.push_back ({ pl ("Wyjście"), { 784, 58, 208, 228 } });
    place ("doubler", 800, 90);
    place ("tape", 896, 90);
    place ("out", 848, 186);

    // rzad 2
    panels.push_back ({ pl ("Echo taśmowe"), { 8, 294, 560, 238 } });
    combos.at ("echoSync")->setBounds (22, 322, 200, 26);
    x = 22;
    for (auto* id : { "echoMs", "echoFb", "echoWow", "echoTone", "echoMix" }) { place (id, x, 370); x += 108; }

    panels.push_back ({ pl ("Przestrzeń"), { 576, 294, 416, 238 } });
    combos.at ("room")->setBounds (590, 322, 200, 26);
    place ("roomSize", 620, 370);
    place ("roomMix", 760, 370);
}
