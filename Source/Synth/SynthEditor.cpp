#include "SynthEditor.h"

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

// ====================================================================== przeciaganie MIDI
void SynthDragBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (hover ? ui::rust.withAlpha (0.25f) : ui::cell);
    g.fillRoundedRectangle (r, 6.0f);
    juce::Path path; path.addRoundedRectangle (r, 6.0f);
    const float dash[] = { 6.0f, 4.0f };
    juce::PathStrokeType (1.5f).createDashedStroke (path, path, dash, 2);
    g.setColour (ui::rust); g.fillPath (path);
    g.setColour (ui::paper);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (text, getLocalBounds().reduced (6), juce::Justification::centred, 3);
}

void SynthDragBox::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile) return;
    dragging = true;
    const auto f = makeFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
}

// ====================================================================== edytor
SynthEditor::SynthEditor (SynthProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    lnf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    lnf.setColour (juce::Slider::rotarySliderFillColourId, ui::rust);
    lnf.setColour (juce::Slider::thumbColourId, ui::paper);
    lnf.setColour (juce::Slider::trackColourId, ui::rust);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::ComboBox::backgroundColourId, ui::cell);
    lnf.setColour (juce::ComboBox::outlineColourId, ui::cellB);
    lnf.setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::rust);
    lnf.setColour (juce::TextButton::buttonColourId, ui::cell);
    lnf.setColour (juce::TextButton::buttonOnColourId, ui::rust);
    lnf.setColour (juce::Label::textColourId, ui::paper);
    lnf.setColour (juce::ToggleButton::tickColourId, ui::rust);
    setLookAndFeel (&lnf);

    title.setText ("BLOKOWISKO SYNTH", juce::dontSendNotification);
    title.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    addAndMakeVisible (title);

    // presety: region -> epoka
    {
        const auto& ps = bsynth::presets();
        auto* root = presetBox.getRootMenu();
        for (int r = 0; r < 2; ++r)
        {
            juce::PopupMenu sub;
            for (int e = 0; e < 2; ++e)
            {
                sub.addSectionHeader (pl (bsynth::eraName (e)));
                for (size_t i = 0; i < ps.size(); ++i)
                    if (ps[i].region == r && ps[i].era == e) sub.addItem ((int) i + 1, pl (ps[i].name));
            }
            root->addSubMenu (pl (bsynth::regionName (r)), sub);
        }
        for (size_t i = 0; i < ps.size(); ++i) if (ps[i].region == bsynth::OTHER) root->addItem ((int) i + 1, pl (ps[i].name));
    }
    presetBox.setTextWhenNothingSelected (pl ("Twoje brzmienie"));
    presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) { proc.applyPreset (presetBox.getSelectedId() - 1); updateHint(); } };
    addAndMakeVisible (presetBox);

    playButton.setClickingTogglesState (true);
    runAtt = std::make_unique<ButtonAtt> (proc.apvts, "run", playButton);
    playButton.setTooltip (pl ("Gra progresję bez włączania transportu w DAW. Gdy DAW gra, syntezator chodzi z nim równo."));
    addAndMakeVisible (playButton);
    tempoAtt = std::make_unique<SliderAtt> (proc.apvts, "tempo", tempo);
    tempo.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 22);
    addAndMakeVisible (tempo);

    for (auto* l : { &hint, &info, &howTo })
    {
        l->setFont (juce::FontOptions (13.0f));
        l->setColour (juce::Label::textColourId, ui::dim);
        l->setJustificationType (juce::Justification::topLeft);
        l->setMinimumHorizontalScale (0.8f);
        addAndMakeVisible (*l);
    }

    // akordy
    combo ("key", "Tonacja utworu (tonika progresji).");
    combo ("prog", "Następstwo akordów. Cyfry rzymskie: małe = molowy, duże = durowy.");
    combo ("chordLen", "Ile trwa jeden akord.");
    combo ("chordRhythm", "Jak grane są akordy: plama, ósemki, synkopa albo arpeggio.");
    combo ("bassRhythm", "Jak grana jest linia basu (z prymy akordu albo nuty po ukośniku).");
    combo ("octave", "Przesuwa akordy o oktawę.");
    combo ("layer", "Co gra syntezator, gdy działa sekwencer: akordy, bas albo oba naraz.");
    toggle ("sevenths", "Septymy", "Dodaje septymy: molowe akordy stają się m7, durowe maj7 (na V i VII – septymowe).");
    toggle ("seq", "Sekwencer gra progresję", "Włączony: progresja gra sama, gdy FL gra albo nagrywa. Wyłączony (domyślnie): syntezator gra tylko nuty z piano rolla i klawiatury.");

    dragChords.text = pl ("CHWYĆ: AKORDY\ndo piano rolla");
    dragChords.makeFile = [this] { return proc.writeMidiToTemp (0); };
    dragChords.setTooltip (pl ("Przeciągnij do piano rolla albo na playlistę FL. Rytm i długość jak ustawione wyżej, co najmniej 4 takty."));
    dragBass.text = pl ("CHWYĆ: BAS\ndo piano rolla");
    dragBass.makeFile = [this] { return proc.writeMidiToTemp (1); };
    dragBass.setTooltip (pl ("Linia basu do tej samej progresji – wrzuć ją na osobny kanał z basem."));
    addAndMakeVisible (dragChords); addAndMakeVisible (dragBass);

    saveButton.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (pl ("Zapisz akordy i bas jako MIDI"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("progresja.mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (f != juce::File()) proc.writeMidi (f.withFileExtension ("mid"), 2); });
    };
    exportButton.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (pl ("Folder na bibliotekę akordów"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (f == juce::File()) return;
            const auto dir = f.getChildFile ("Blokowisko Akordy");
            const int n = proc.exportLibrary (dir);
            info.setText (pl ("Zapisano ") + juce::String (n) + pl (" plików MIDI (wszystkie progresje w obecnej tonacji i rytmie) do „") + dir.getFullPathName() + pl ("”."), juce::dontSendNotification);
        });
    };
    addAndMakeVisible (saveButton); addAndMakeVisible (exportButton);
    info.setText (pl ("Akordy i bas to zwykłe nuty MIDI – po przeciągnięciu możesz je dowolnie poprawiać w piano rollu i grać nimi dowolnym instrumentem."), juce::dontSendNotification);

    // oscylatory
    combo ("waveA", "Kształt oscylatora A.");
    combo ("waveB", "Kształt oscylatora B.");
    knob ("pw", "PW", "Szerokość impulsu prostokąta (50% = pełny prostokąt).");
    knob ("octB", "Okt. B", "Oktawa oscylatora B względem A.");
    knob ("detune", "Rozstr.", "Rozstrojenie B względem A – gęstość i bicie.");
    knob ("mixB", "Mix B", "Głośność oscylatora B.");
    knob ("sub", "Sub", "Prostokąt oktawę niżej.");
    knob ("noise", "Szum", "Szum biały – oddech, perkusyjny atak.");
    knob ("fm", "FM", "Modulacja częstotliwości A przez B – metaliczne dzwonki jak w cyfrowych syntezatorach.");
    // filtr
    combo ("filter", "Drabinka 24 dB jak w Moogu i Transcendencie, Polivoks – ostry i przesterowany, gładki 12 dB – miękki jak w polifonach.");
    knob ("cutoff", "Odcięcie", "Częstotliwość filtra.");
    knob ("reso", "Rezonans", "Podbicie przy odcięciu. Wysoko piszczy.");
    knob ("fenv", "Obwiednia", "Jak mocno obwiednia filtra otwiera (lub zamyka) filtr.");
    knob ("drive", "Przester", "Przesterowanie wejścia filtra.");
    knob ("keytrack", "Śledzenie", "Wyższe nuty otwierają filtr bardziej.");
    // obwiednie
    for (auto* id : { "fA", "fD", "fS", "fR" }) knob (id, id[1] == 'A' ? "Atak" : (id[1] == 'D' ? "Opadanie" : (id[1] == 'S' ? "Podtrzym." : "Wybrzm.")), "Obwiednia filtra.");
    for (auto* id : { "aA", "aD", "aS", "aR" }) knob (id, id[1] == 'A' ? "Atak" : (id[1] == 'D' ? "Opadanie" : (id[1] == 'S' ? "Podtrzym." : "Wybrzm.")), "Obwiednia głośności.");
    // LFO
    knob ("lfoRate", "Tempo", "Szybkość LFO.");
    knob ("lfoPitch", "Wibrato", "LFO na wysokość dźwięku.");
    knob ("lfoPwm", "PWM", "LFO na szerokość impulsu – „pływający” prostokąt.");
    knob ("lfoCutoff", "Filtr", "LFO na filtr.");
    // gra
    toggle ("mono", "Mono", "Jeden głos naraz – do basu i melodii. Z poślizgiem nuty przechodzą płynnie.");
    knob ("glide", "Poślizg", "Czas przejścia między nutami w trybie mono.");
    // efekty
    combo ("ens", "Chorus Juno I (ok. 0,4 Hz) i II (ok. 0,6 Hz, głębiej) – ciemny chorus BBD jak w Juno-60 – albo ensemble jak w smyczkach Solina / ARP Omni.");
    combo ("console", "Stół / przedwzmacniacz: Helios (Strawberry), Neve 1073, SSL 4000E albo stół z PRL (przybliżenie).");
    combo ("tapeType", "Rodzaj taśmy dla gałki Taśma: studio 2\", szpulowiec, kaseta albo kopia z kopii. Szum wyłączony.");
    combo ("era", "Pasmo epoki. Old school: 45 Hz – 11,5 kHz i łagodne nasycenie. Modern ciemny: góra do 8,5 kHz.");
    knob ("consDrive", "Nasycenie", "Jak mocno sygnał wchodzi w transformatory stołu.");
    combo ("echoSync", "Echo w rytmie utworu.");
    combo ("room", "Pogłos.");
    knob ("ensMix", "Chorus", "Ile chorusa / ensemble.");
    knob ("echoFb", "Powtórz.", "Ile razy wraca echo.");
    knob ("echoMix", "Echo", "Głośność echa.");
    knob ("roomMix", "Pogłos", "Ile pogłosu.");
    knob ("tape", "Taśma", "Ile taśmy: nasycenie, garb basu, utrata góry i lekkie pływanie – zależnie od rodzaju taśmy.");
    knob ("volume", "Głośność", "Głośność wyjścia (na końcu działa ogranicznik).");

    howTo.setText (pl ("1. Wybierz tonację i progresję.\n2. Kliknij GRAJ, żeby posłuchać.\n3. Przeciągnij AKORDY i BAS do piano rolla.\n4. Żeby progresja grała sama razem z FL, włącz „Sekwencer gra progresję” (domyślnie wyłączony – syntezator gra wtedy tylko nuty z piano rolla)."), juce::dontSendNotification);
    setSize (1180, 732);
    updateHint();
    chordNames = proc.currentChordNames();
    startTimerHz (20);
}

SynthEditor::~SynthEditor() { setLookAndFeel (nullptr); }

void SynthEditor::knob (const char* id, const char* label, const char* tip)
{
    auto k = std::make_unique<Knob>();
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 16);
    k->att = std::make_unique<SliderAtt> (proc.apvts, id, k->s);
    k->s.setTooltip (pl (tip));
    k->label.setText (pl (label), juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (k->s); addAndMakeVisible (k->label);
    knobs[id] = std::move (k);
}

juce::ComboBox& SynthEditor::combo (const char* id, const char* tip)
{
    auto c = std::make_unique<juce::ComboBox>();
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) c->addItemList (prm->choices, 1);
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, id, *c));
    c->setTooltip (pl (tip));
    addAndMakeVisible (*c);
    auto& ref = *c;
    combos[id] = std::move (c);
    return ref;
}

juce::ToggleButton& SynthEditor::toggle (const char* id, const char* text, const char* tip)
{
    auto t = std::make_unique<juce::ToggleButton> (pl (text));
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, id, *t));
    t->setTooltip (pl (tip));
    addAndMakeVisible (*t);
    auto& ref = *t;
    toggles[id] = std::move (t);
    return ref;
}

void SynthEditor::place (const char* id, int x, int y)
{
    auto& k = *knobs.at (id);
    k.label.setBounds (x - 4, y, 66, 14);
    k.s.setBounds (x, y + 14, 58, 64);
}

void SynthEditor::updateHint()
{
    const auto& ps = bsynth::presets();
    const int i = presetBox.getSelectedId() - 1;
    if (i >= 0 && i < (int) ps.size())
        hint.setText (pl (bsynth::regionName (ps[(size_t) i].region)) + (ps[(size_t) i].region < 2 ? pl (" · ") + pl (ps[(size_t) i].era ? "modern" : "old school") : juce::String())
                      + pl (" — ") + pl (ps[(size_t) i].hint), juce::dontSendNotification);
    lastPreset = proc.currentPreset;
}

void SynthEditor::timerCallback()
{
    const auto names = proc.currentChordNames();
    const int c = proc.getCurrentChord();
    if (names != chordNames || c != lastChord) { chordNames = names; lastChord = c; repaint (chordArea); }
    const bool run = playButton.getToggleState();
    if (run != lastRun || playButton.getButtonText().isEmpty()) { lastRun = run; playButton.setButtonText (run ? "STOP" : "GRAJ"); }
    if (proc.currentPreset != lastPreset) { presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification); updateHint(); }
}

void SynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    for (const auto& pn : panels)
    {
        g.setColour (ui::panel); g.fillRoundedRectangle (pn.r.toFloat(), 8.0f);
        g.setColour (ui::rust); g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (pn.title.toUpperCase(), pn.r.getX() + 12, pn.r.getY() + 6, pn.r.getWidth() - 24, 16, juce::Justification::left);
    }
    g.setColour (ui::dim); g.setFont (juce::FontOptions (11.0f));
    for (const auto& [text, r] : captions) g.drawText (text, r, juce::Justification::left);

    // akordy progresji, biezacy podswietlony
    g.setColour (ui::cell); g.fillRoundedRectangle (chordArea.toFloat(), 6.0f);
    if (! chordNames.isEmpty())
    {
        const float w = (float) chordArea.getWidth() / (float) chordNames.size();
        for (int i = 0; i < chordNames.size(); ++i)
        {
            auto r = juce::Rectangle<float> ((float) chordArea.getX() + i * w, (float) chordArea.getY(), w, (float) chordArea.getHeight()).reduced (3);
            if (i == lastChord) { g.setColour (ui::rust); g.fillRoundedRectangle (r, 5.0f); }
            g.setColour (ui::paper);
            g.setFont (juce::FontOptions (chordNames.size() > 4 ? 18.0f : 24.0f, juce::Font::bold));
            g.drawFittedText (chordNames[i], r.toNearestInt(), juce::Justification::centred, 1);
        }
    }
}

void SynthEditor::resized()
{
    panels.clear(); captions.clear();
    title.setBounds (16, 10, 270, 36);
    presetBox.setBounds (290, 14, 300, 28);
    playButton.setBounds (600, 12, 80, 32);
    tempo.setBounds (690, 14, 180, 28);
    captions[pl ("Brzmienie")] = { 292, 0, 200, 14 };
    captions[pl ("Tempo bez DAW")] = { 692, 0, 200, 14 };
    hint.setBounds (16, 48, 1150, 22);

    // ---- akordy i bas
    panels.push_back ({ pl ("Akordy i bas"), { 8, 76, 428, 648 } });
    auto cap = [this] (const char* t, int x, int y, int w) { captions[pl (t)] = { x, y, w, 14 }; };
    cap ("Tonacja", 22, 100, 80);              combos.at ("key")->setBounds (22, 116, 80, 26);
    cap ("Progresja", 112, 100, 200);          combos.at ("prog")->setBounds (112, 116, 310, 26);
    cap ("Długość akordu", 22, 150, 140);      combos.at ("chordLen")->setBounds (22, 166, 130, 26);
    cap ("Oktawa", 162, 150, 80);              combos.at ("octave")->setBounds (162, 166, 70, 26);
    toggles.at ("sevenths")->setBounds (246, 166, 120, 26);
    cap ("Rytm akordów", 22, 200, 200);        combos.at ("chordRhythm")->setBounds (22, 216, 196, 26);
    cap ("Rytm basu", 226, 200, 200);          combos.at ("bassRhythm")->setBounds (226, 216, 196, 26);
    chordArea = { 22, 256, 400, 66 };
    cap ("Sekwencer gra", 22, 334, 200);       combos.at ("layer")->setBounds (22, 350, 160, 26);
    toggles.at ("seq")->setBounds (192, 350, 230, 26);
    dragChords.setBounds (22, 390, 196, 92);
    dragBass.setBounds (226, 390, 196, 92);
    saveButton.setBounds (22, 492, 400, 28);
    exportButton.setBounds (22, 526, 400, 28);
    info.setBounds (22, 566, 400, 150);

    // ---- syntezator
    const int X = 444;
    panels.push_back ({ pl ("Oscylatory"), { X, 76, 448, 196 } });
    cap ("A", X + 14, 100, 20); combos.at ("waveA")->setBounds (X + 30, 98, 120, 24);
    cap ("B", X + 164, 100, 20); combos.at ("waveB")->setBounds (X + 180, 98, 120, 24);
    int x = X + 12;
    for (auto* id : { "pw", "octB", "detune", "mixB", "sub", "noise", "fm" }) { place (id, x, 132); x += 62; }

    panels.push_back ({ pl ("Filtr"), { X + 456, 76, 272, 196 } });
    combos.at ("filter")->setBounds (X + 470, 98, 244, 24);
    x = X + 466;
    for (auto* id : { "cutoff", "reso", "fenv", "drive" }) { place (id, x, 132); x += 62; }

    panels.push_back ({ pl ("Obwiednia filtra"), { X, 280, 262, 128 } });
    x = X + 8; for (auto* id : { "fA", "fD", "fS", "fR" }) { place (id, x, 302); x += 62; }
    panels.push_back ({ pl ("Obwiednia głośności"), { X + 270, 280, 262, 128 } });
    x = X + 278; for (auto* id : { "aA", "aD", "aS", "aR" }) { place (id, x, 302); x += 62; }
    panels.push_back ({ pl ("Gra"), { X + 540, 280, 188, 128 } });
    toggles.at ("mono")->setBounds (X + 552, 312, 70, 26);
    place ("glide", X + 630, 302);

    panels.push_back ({ "LFO", { X, 416, 330, 128 } });
    x = X + 8; for (auto* id : { "lfoRate", "lfoPitch", "lfoPwm", "lfoCutoff" }) { place (id, x, 438); x += 62; }
    place ("keytrack", X + 262, 438);
    knobs.at ("keytrack")->label.setText (pl ("Śledzenie"), juce::dontSendNotification);

    panels.push_back ({ pl ("Efekty"), { X + 338, 416, 390, 308 } });
    cap ("Chorus", X + 352, 438, 100);  combos.at ("ens")->setBounds (X + 352, 454, 170, 24);
    cap ("Echo", X + 352, 484, 100);    combos.at ("echoSync")->setBounds (X + 352, 500, 170, 24);
    cap ("Pogłos", X + 352, 530, 100);  combos.at ("room")->setBounds (X + 352, 546, 170, 24);
    place ("ensMix", X + 536, 438); place ("echoFb", X + 600, 438); place ("echoMix", X + 664, 438);
    place ("roomMix", X + 536, 528); place ("tape", X + 600, 528); place ("volume", X + 664, 528);
    cap ("Stół", X + 352, 580, 100);  combos.at ("console")->setBounds (X + 352, 596, 170, 24);
    cap ("Taśma", X + 352, 626, 100); combos.at ("tapeType")->setBounds (X + 352, 642, 170, 24);
    cap ("Epoka", X + 352, 672, 100);      combos.at ("era")->setBounds (X + 352, 688, 170, 24);
    place ("consDrive", X + 600, 618);
    knobs.at ("keytrack")->s.setTooltip (pl ("Wyższe nuty otwierają filtr bardziej."));

    panels.push_back ({ pl ("Jak używać"), { X, 552, 330, 172 } });
    howTo.setBounds (X + 12, 576, 306, 140);
}
