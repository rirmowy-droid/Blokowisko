#include "PluginEditor.h"

using namespace blok;

// ====================================================================== StepGrid
void StepGrid::paint (juce::Graphics& g)
{
    const auto& p = proc.pattern();
    const int len = p.length;
    const int step = proc.getPlayStep();
    const int rh = rowH();
    const float cw = colW();
    const bool threeFour = (len % 12 == 0) && (len % 16 != 0);
    const int beat = 4, bar = threeFour ? 12 : 16;

    for (int l = 0; l < kNumLanes; ++l)
    {
        for (int s = 0; s < kMaxSteps; ++s)
        {
            auto r = juce::Rectangle<float> ((float) s * cw, (float) (l * rh), cw, (float) rh).reduced (1.5f, 2.0f);
            if (s >= len) { g.setColour (ui::bg.brighter (0.03f)); g.fillRect (r); continue; }
            const bool beatCol = (s / beat) % 2 == 0;
            g.setColour (beatCol ? ui::cellB : ui::cell);
            g.fillRoundedRectangle (r, 2.0f);
            const uint8_t v = p.steps[(size_t) l][(size_t) s];
            if (v)
            {
                g.setColour (v == 2 ? ui::rust : ui::paper);
                g.fillRoundedRectangle (r.reduced (2.0f), 2.0f);
            }
            if (s == step)
            {
                g.setColour (juce::Colours::white.withAlpha (v ? 0.45f : 0.12f));
                g.fillRoundedRectangle (r, 2.0f);
            }
        }
    }
    // linie taktow
    g.setColour (ui::rust.withAlpha (0.6f));
    for (int s = bar; s < len; s += bar)
        g.fillRect ((float) s * cw - 1.0f, 0.0f, 2.0f, (float) getHeight());
}

bool StepGrid::cellAt (juce::Point<int> pos, int& lane, int& step) const
{
    lane = pos.y / juce::jmax (1, rowH());
    step = (int) ((float) pos.x / colW());
    return lane >= 0 && lane < kNumLanes && step >= 0 && step < proc.pattern().length;
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    int l, s;
    if (! cellAt (e.getPosition(), l, s)) return;
    const uint8_t cur = proc.pattern().steps[(size_t) l][(size_t) s];
    const bool accent = e.mods.isRightButtonDown() || e.mods.isShiftDown();
    if (accent) paintValue = cur == 2 ? 1 : 2;
    else        paintValue = cur ? 0 : 1;
    dragLane = l;
    proc.setStep (l, s, paintValue);
    if (paintValue && onAudition) onAudition (l);
    repaint();
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    int l, s;
    if (! cellAt (e.getPosition(), l, s) || l != dragLane) return;
    if (proc.pattern().steps[(size_t) l][(size_t) s] != paintValue) { proc.setStep (l, s, paintValue); repaint(); }
}

// ====================================================================== MidiDragArea
void MidiDragArea::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (hover ? ui::rust.withAlpha (0.25f) : ui::cell);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (ui::rust);
    const float dash[] = { 6.0f, 4.0f };
    juce::Path path; path.addRoundedRectangle (r, 6.0f);
    juce::PathStrokeType (1.5f).createDashedStroke (path, path, dash, 2);
    g.fillPath (path);
    g.setColour (ui::paper);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawFittedText (pl ("CHWYĆ I PRZECIĄGNIJ MIDI\ndo piano rolla albo playlisty FL"), getLocalBounds().reduced (6), juce::Justification::centred, 2);
}

void MidiDragArea::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile) return;
    dragging = true;
    const auto f = makeFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; repaint(); });
}

// ====================================================================== Editor
BlokEditor::BlokEditor (BlokProcessor& p) : AudioProcessorEditor (p), proc (p), grid (p)
{
    lnf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    lnf.setColour (juce::Slider::rotarySliderFillColourId, ui::rust);
    lnf.setColour (juce::Slider::thumbColourId, ui::paper);
    lnf.setColour (juce::Slider::trackColourId, ui::rust);
    lnf.setColour (juce::ComboBox::backgroundColourId, ui::cell);
    lnf.setColour (juce::ComboBox::outlineColourId, ui::cellB);
    lnf.setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::rust);
    lnf.setColour (juce::TextButton::buttonColourId, ui::cell);
    lnf.setColour (juce::TextButton::buttonOnColourId, ui::rust);
    lnf.setColour (juce::Label::textColourId, ui::paper);
    lnf.setColour (juce::ToggleButton::tickColourId, ui::rust);
    lnf.setColour (juce::ResizableWindow::backgroundColourId, ui::bg);
    setLookAndFeel (&lnf);

    title.setText ("BLOKOWISKO", juce::dontSendNotification);
    title.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, ui::paper);
    addAndMakeVisible (title);

    // automat
    for (int i = 0; i < kNumMachines; ++i) machineBox.addItem (pl (machine (i).name), i + 1);
    machineAtt = std::make_unique<ComboAtt> (proc.apvts, "machine", machineBox);
    machineBox.setTooltip (pl ("Który automat perkusyjny gra. Wszystkie (poza „Twoje sample”) są syntezowane, jak w oryginalnych obwodach."));
    addAndMakeVisible (machineBox);

    // biblioteka
    rebuildPatternBox();
    patternBox.onChange = [this] {
        const int id = patternBox.getSelectedId();
        if (id > 0) { proc.loadLibraryPattern (id - 1, withMachine.getToggleState()); lengthBox.setSelectedId (proc.pattern().length, juce::dontSendNotification); updateTexts(); grid.repaint(); }
    };
    addAndMakeVisible (patternBox);
    withMachine.setToggleState (true, juce::dontSendNotification);
    withMachine.setTooltip (pl ("Gdy włączone, wybór rytmu przełącza też automat na ten, który do niego pasuje."));
    addAndMakeVisible (withMachine);

    playButton.setClickingTogglesState (true);
    runAtt = std::make_unique<ButtonAtt> (proc.apvts, "run", playButton);
    playButton.setTooltip (pl ("Odtwarza wzór bez włączania transportu w DAW. Gdy DAW gra, wtyczka i tak chodzi z nim równo."));
    addAndMakeVisible (playButton);

    tempoAtt = std::make_unique<SliderAtt> (proc.apvts, "tempo", tempo);
    tempo.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 22);
    tempo.setTooltip (pl ("Tempo, gdy grasz przyciskiem GRAJ w samodzielnej aplikacji. W DAW wtyczka bierze tempo z projektu."));
    addAndMakeVisible (tempo);

    for (auto* l : { &machineInfo, &patternInfo, &sampleInfo, &gridHelp })
    {
        l->setFont (juce::FontOptions (13.0f));
        l->setColour (juce::Label::textColourId, ui::dim);
        l->setJustificationType (juce::Justification::topLeft);
        l->setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (*l);
    }
    gridHelp.setText (pl ("Klik: uderzenie • prawy klik lub Shift: akcent (czerwony) • przeciągnij, żeby malować • klik w nazwę: odsłuch"), juce::dontSendNotification);

    // siatka i wiersze
    grid.onAudition = [this] (int lane) { if (proc.getPlayStep() < 0) proc.audition (lane); };
    addAndMakeVisible (grid);
    for (int l = 0; l < kNumLanes; ++l)
    {
        auto* b = laneButtons.add (new juce::TextButton (pl (laneName (l))));
        b->onClick = [this, l] { proc.audition (l); };
        b->setTooltip (pl ("Odsłuch. Nuta MIDI: ") + juce::MidiMessage::getMidiNoteName (kLaneNote[(size_t) l], true, true, 3) + " (" + juce::String (kLaneNote[(size_t) l]) + ")");
        addAndMakeVisible (b);
        auto* m = muteButtons.add (new juce::ToggleButton());
        m->setTooltip (pl ("Wycisz"));
        muteAtts.add (new ButtonAtt (proc.apvts, BlokProcessor::laneId ("mute", l), *m));
        addAndMakeVisible (m);
        addKnob (laneKnobs, BlokProcessor::laneId ("tune", l), {}, false);
        addKnob (laneKnobs, BlokProcessor::laneId ("dec", l), {}, false);
        addKnob (laneKnobs, BlokProcessor::laneId ("lvl", l), {}, false);
        addKnob (laneKnobs, BlokProcessor::laneId ("pan", l), {}, false);
    }

    for (int n : { 8, 12, 16, 24, 32 }) lengthBox.addItem (pl ("Długość: ") + juce::String (n) + pl (" kroków"), n);
    lengthBox.setSelectedId (proc.pattern().length, juce::dontSendNotification);
    lengthBox.onChange = [this] { proc.setLength (lengthBox.getSelectedId()); grid.repaint(); };
    addAndMakeVisible (lengthBox);
    clearButton.onClick = [this] { proc.clearPattern(); grid.repaint(); };
    addAndMakeVisible (clearButton);
    seqAtt = std::make_unique<ButtonAtt> (proc.apvts, "seq", seqButton);
    seqButton.setTooltip (pl ("Wyłącz, gdy rytm gra już z piano rolla – wtedy wtyczka reaguje tylko na nuty MIDI i nie dubluje uderzeń."));
    addAndMakeVisible (seqButton);

    // studio
    addKnob (fxKnobs, "swing", "Swing", true)->s.setTooltip (pl ("Opóźnia co drugą szesnastkę. Automaty z lat 80. grały prosto – zostaw 0, chyba że chcesz bujać."));
    addKnob (fxKnobs, "hannett", "Hannett", true)->s.setTooltip (pl ("Bardzo krótkie opóźnienie w stylu cyfrowego AMS, którego Martin Hannett używał na werblu Joy Division. Działa głównie na werbel, tomy i efekty."));
    addKnob (fxKnobs, "hannettMs", "Czas", true)->s.setTooltip (pl ("Czas opóźnienia Hannetta. 10–30 ms pogrubia i poszerza werbel, 60–90 ms daje wyraźne „klepnięcie”."));
    addKnob (fxKnobs, "plate", pl ("Płyta"), true)->s.setTooltip (pl ("Ciemny pogłos płytowy (w stylu EMT). Głównie na werbel i klask, stopa zostaje sucha."));
    addKnob (fxKnobs, "gated", "Bramka", true)->s.setTooltip (pl ("Bramkowany pogłos lat 80.: gęsty pogłos na werblu, tomach i klasku, ucięty bramką tuż po uderzeniu."));
    addKnob (fxKnobs, "gateMs", "Czas bramki", true)->s.setTooltip (pl ("Po ilu milisekundach bramka ucina pogłos. 150–300 ms to klasyka."));
    addKnob (fxKnobs, "hedges", "Talerze", true)->s.setTooltip (pl ("Hi-haty i talerze przez trzy szybkie kompresory w szeregu – tak Mike Hedges uzyskał „totalny sustain” talerzy w „Play For Today” (The Cure)."));
    addKnob (fxKnobs, "squeeze", pl ("Ścisk"), true)->s.setTooltip (pl ("Szybka kompresja całych bębnów (4:1) – zbija transjenty, bębny są gęstsze i równiejsze."));
    addKnob (fxKnobs, "parallel", pl ("Równoległa"), true)->s.setTooltip (pl ("Kompresja równoległa: mocno zgnieciona kopia (20:1) dodana do suchych bębnów. Grubo, a atak zostaje."));
    addKnob (fxKnobs, "tape", pl ("Taśma"), true)->s.setTooltip (pl ("Ile taśmy: nasycenie, garb basu, utrata góry i lekkie pływanie – zależnie od rodzaju taśmy poniżej."));
    addKnob (fxKnobs, "crush", "Bity", true)->s.setTooltip (pl ("Obniża rozdzielczość, jak 12-bitowe automaty samplowe (Yamaha RX, Oberheim DMX)."));
    addKnob (fxKnobs, "master", pl ("Głośność"), true);
    addKnob (fxKnobs, "consDrive", pl ("Nasycenie"), true)->s.setTooltip (pl ("Jak mocno bębny wchodzą w transformatory stołu. Więcej = brudniej i gęściej."));
    auto setupCombo = [this] (juce::ComboBox& b, std::unique_ptr<ComboAtt>& att, const char* id, const char* tip) {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) b.addItemList (c->choices, 1);
        att = std::make_unique<ComboAtt> (proc.apvts, id, b);
        b.setTooltip (pl (tip));
        addAndMakeVisible (b);
    };
    setupCombo (eraBox, eraAtt, "era", "Pasmo jak na nagraniach. Old school: 45 Hz – 11,5 kHz i łagodne nasycenie (zmierzone na Joy Division, Kino, Madame). Modern ciemny: ciemna góra do 8,5 kHz (Molchat Doma).");
    setupCombo (consoleBox, consoleAtt, "console", "Stół / przedwzmacniacz. Helios – Strawberry Studios (Hannett, Joy Division). Neve 1073 – gruby środek. SSL – czysto i ciasno. Z PRL – węższe pasmo, szybciej się przesterowuje (przybliżenie).");
    setupCombo (tapeTypeBox, tapeTypeAtt, "tapeType", "Rodzaj taśmy dla gałki Taśma: studio 2\", domowy szpulowiec, kaseta albo kopia z kopii (magnitizdat). Szum taśmy wyłączony.");
    studioBox.addItemList (BlokProcessor::studioNames(), 1);
    studioBox.setTextWhenNothingSelected (pl ("Gotowe ustawienie studia…"));
    studioBox.setTooltip (pl ("Ustawia naraz efekty i kompresję w sekcji Studio. Potem możesz dalej kręcić gałkami."));
    studioBox.onChange = [this] { if (studioBox.getSelectedId() > 0) proc.applyStudio (studioBox.getSelectedId() - 1); };
    addAndMakeVisible (studioBox);

    // MIDI
    for (int b : { 1, 2, 4, 8 }) barsBox.addItem (juce::String (b) + (b == 1 ? pl (" takt") : (b < 5 ? pl (" takty") : pl (" taktów"))), b);
    barsBox.setSelectedId (4, juce::dontSendNotification);
    addAndMakeVisible (barsBox);
    dragArea.makeFile = [this] { return proc.writeMidiToTemp (barsBox.getSelectedId()); };
    dragArea.setTooltip (pl ("Chwyć myszką i upuść w piano rollu albo na playliście FL. Nuty są w standardzie GM (stopa C1=36, werbel D1=38…), więc zagrają też na FPC."));
    addAndMakeVisible (dragArea);
    saveMidiButton.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (pl ("Zapisz rytm jako MIDI"),
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::String (safeFileName (proc.pattern().name)) + ".mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f != juce::File()) proc.writeMidi (f.withFileExtension ("mid"), barsBox.getSelectedId());
        });
    };
    addAndMakeVisible (saveMidiButton);
    exportAllButton.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (pl ("Wybierz folder na całą bibliotekę MIDI"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            const int n = proc.exportLibrary (f.getChildFile ("Blokowisko MIDI"));
            sampleInfo.setText (pl ("Zapisano ") + juce::String (n) + pl (" plików MIDI do „") + f.getChildFile ("Blokowisko MIDI").getFullPathName() + pl ("”."), juce::dontSendNotification);
        });
    };
    addAndMakeVisible (exportAllButton);

    // sample
    sampleButton.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (pl ("Folder z samplami automatu (WAV)"), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            sampleInfo.setText (proc.loadSampleFolder (f), juce::dontSendNotification);
            if (auto* m = proc.apvts.getParameter ("machine")) m->setValueNotifyingHost (m->convertTo0to1 ((float) (kNumMachines - 1)));
        });
    };
    addAndMakeVisible (sampleButton);
    if (proc.getSampleFolderName().isNotEmpty())
        sampleInfo.setText (pl ("Folder: ") + proc.getSampleFolderName(), juce::dontSendNotification);
    else
        sampleInfo.setText (pl ("Wybierz folder z WAV-ami (np. darmowe sample DMX, LinnDrum, RX-11). Pliki dopasuję po nazwach."), juce::dontSendNotification);

    setSize (1060, 790);
    updateTexts();
    startTimerHz (30);
}

BlokEditor::~BlokEditor() { setLookAndFeel (nullptr); }

BlokEditor::Knob* BlokEditor::addKnob (juce::OwnedArray<Knob>& list, const juce::String& id, const juce::String& label, bool withBox)
{
    auto* k = list.add (new Knob());
    if (withBox) k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 18);
    k->s.setPopupDisplayEnabled (! withBox, true, this);
    k->att = std::make_unique<SliderAtt> (proc.apvts, id, k->s);
    if (auto* prm = proc.apvts.getParameter (id)) { if (k->s.getTooltip().isEmpty()) k->s.setTooltip (prm->getName (64)); }
    addAndMakeVisible (k->s);
    if (label.isNotEmpty())
    {
        k->label.setText (label, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        addAndMakeVisible (k->label);
    }
    return k;
}

void BlokEditor::rebuildPatternBox()
{
    patternBox.clear (juce::dontSendNotification);
    const auto& lib = library();
    std::string cat;
    for (size_t i = 0; i < lib.size(); ++i)
    {
        if (lib[i].category != cat) { cat = lib[i].category; patternBox.addSectionHeading (pl (cat)); }
        patternBox.addItem (pl (lib[i].name), (int) i + 1);
    }
    patternBox.setTextWhenNothingSelected (pl ("Twój rytm"));
    patternBox.setSelectedId (proc.getLibraryIndex() + 1, juce::dontSendNotification);
}

void BlokEditor::updateTexts()
{
    const int m = juce::jlimit (0, kNumMachines - 1, machineBox.getSelectedId() - 1);
    machineInfo.setText (pl (machine (m).blurb), juce::dontSendNotification);
    const auto& lib = library();
    const int idx = proc.getLibraryIndex();
    if (idx >= 0 && idx < (int) lib.size())
        patternInfo.setText (pl (lib[(size_t) idx].hint) + pl ("  Sugerowane tempo: ") + juce::String (juce::roundToInt (lib[(size_t) idx].bpm)) + " BPM.", juce::dontSendNotification);
    lastMachine = m;
}

void BlokEditor::timerCallback()
{
    const int step = proc.getPlayStep();
    if (step != grid.lastStep) { grid.lastStep = step; grid.repaint(); }
    const bool run = playButton.getToggleState();
    if (run != lastRun || playButton.getButtonText().isEmpty()) { lastRun = run; playButton.setButtonText (run ? "STOP" : "GRAJ"); }
    if (machineBox.getSelectedId() - 1 != lastMachine) updateTexts();
}

void BlokEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    auto drawPanel = [&g] (juce::Rectangle<int> r, const juce::String& t) {
        g.setColour (ui::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (ui::rust);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (t.toUpperCase(), r.getX() + 12, r.getY() + 6, r.getWidth() - 24, 16, juce::Justification::left);
    };
    drawPanel (gridPanel, pl ("Rytm"));
    drawPanel (fxPanel, pl ("Studio"));
    drawPanel (midiPanel, pl ("MIDI do piano rolla"));
    drawPanel (samplePanel, pl ("Twoje sample"));

    g.setColour (ui::dim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (pl ("Automat"), 214, 6, 120, 14, juce::Justification::left);
    g.drawText (pl ("Rytm z biblioteki"), 414, 6, 160, 14, juce::Justification::left);
    g.drawText (pl ("Tempo bez DAW"), 912, 6, 140, 14, juce::Justification::left);
    const char* heads[4] = { "strój", "długość", "poziom", "pan" };
    for (int i = 0; i < 4; ++i)
        g.drawText (pl (heads[i]), knobHeader.getX() + i * 58, knobHeader.getY(), 58, 14, juce::Justification::centred);
    g.drawText ("M", 124, knobHeader.getY(), 26, 14, juce::Justification::centred);

    // numeracja krokow
    const auto gb = grid.getBounds();
    const float cw = (float) gb.getWidth() / (float) kMaxSteps;
    for (int s = 0; s < proc.pattern().length; s += 4)
        g.drawText (juce::String (s / 4 + 1), (int) ((float) gb.getX() + s * cw), gb.getY() - 15, 30, 14, juce::Justification::left);
}

void BlokEditor::resized()
{
    title.setBounds (16, 10, 190, 40);
    machineBox.setBounds (210, 22, 190, 28);
    patternBox.setBounds (410, 22, 258, 28);
    withMachine.setBounds (674, 22, 146, 28);
    playButton.setBounds (826, 20, 78, 32);
    tempo.setBounds (910, 22, 136, 28);

    machineInfo.setBounds (16, 58, 520, 40);
    patternInfo.setBounds (544, 58, 500, 40);

    gridPanel = { 8, 102, 1044, 404 };
    knobHeader = { 806, 126, 232, 14 };
    const int gy = 142, rh = 31;
    grid.setBounds (156, gy, 640, rh * kNumLanes);
    for (int l = 0; l < kNumLanes; ++l)
    {
        const int y = gy + l * rh;
        laneButtons[l]->setBounds (16, y + 2, 104, rh - 4);
        muteButtons[l]->setBounds (126, y + 3, 26, rh - 6);
        for (int k = 0; k < 4; ++k)
            laneKnobs[l * 4 + k]->s.setBounds (806 + k * 58 + 14, y, 30, rh);
    }
    const int ty = gy + rh * kNumLanes + 8;
    lengthBox.setBounds (156, ty, 170, 26);
    clearButton.setBounds (332, ty, 84, 26);
    seqButton.setBounds (424, ty, 170, 26);
    gridHelp.setBounds (600, ty + 4, 446, 26);

    fxPanel = { 8, 514, 492, 268 };
    studioBox.setBounds (180, 518, 310, 22);
    for (int i = 0; i < fxKnobs.size(); ++i)
    {
        // kolejnosc: swing, hannett, czas, plyta, bramka, czas bramki | talerze, scisk, rownolegla, tasma, bity, glosnosc
        auto* k = fxKnobs[i];
        int col = i % 6, row = i / 6;
        if (i == 12) { col = 5; row = 2; } // nasycenie stolu obok listy stolow
        const int x = 22 + col * 80, y = (i == 12 ? 698 : 544 + row * 86);
        k->label.setBounds (x - 6, y, 76, 15);
        k->s.setBounds (x, y + 15, 64, 68);
    }

    eraBox.setBounds (22, 724, 132, 24);
    consoleBox.setBounds (160, 724, 132, 24);
    tapeTypeBox.setBounds (298, 724, 112, 24);

    midiPanel = { 508, 514, 330, 268 };
    barsBox.setBounds (520, 540, 110, 26);
    saveMidiButton.setBounds (636, 540, 190, 26);
    dragArea.setBounds (520, 574, 306, 92);
    exportAllButton.setBounds (520, 674, 306, 28);

    samplePanel = { 846, 514, 206, 268 };
    sampleButton.setBounds (856, 540, 186, 28);
    sampleInfo.setBounds (856, 574, 186, 200);
}
