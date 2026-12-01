#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace blok;

namespace
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;

juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }

int laneForNote (int note)
{
    switch (note)
    {
        case 35: case 36: return BD;
        case 37: return RIM;
        case 38: case 40: return SD;
        case 39: return CLAP;
        case 42: case 44: return CH;
        case 41: case 43: case 45: return TOML;
        case 46: return OH;
        case 47: case 48: return TOMH;
        case 49: case 51: case 52: case 55: case 57: case 59: return CYM;
        case 50: case 54: case 56: case 58: return SYN;
        default: return -1;
    }
}
} // namespace

BlokProcessor::BlokProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Wyjscie", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLOK", createLayout())
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pMachine = get ("machine"); pSwing = get ("swing"); pTempo = get ("tempo"); pRun = get ("run"); pSeq = get ("seq");
    pHan = get ("hannett"); pHanMs = get ("hannettMs"); pPlate = get ("plate"); pTape = get ("tape"); pCrush = get ("crush"); pMaster = get ("master");
    pGated = get ("gated"); pGateMs = get ("gateMs"); pHedges = get ("hedges"); pSqueeze = get ("squeeze"); pParallel = get ("parallel");
    pEra = get ("era"); pConsole = get ("console"); pConsDrive = get ("consDrive"); pTapeType = get ("tapeType");
    for (int l = 0; l < kNumLanes; ++l)
    {
        pLvl[l] = get (laneId ("lvl", l)); pTune[l] = get (laneId ("tune", l)); pDec[l] = get (laneId ("dec", l));
        pPan[l] = get (laneId ("pan", l)); pMute[l] = get (laneId ("mute", l));
    }
    engine.pattern = library()[0];
    for (auto& s : engine.samples) s.store (nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout BlokProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    juce::StringArray machines;
    for (int i = 0; i < kNumMachines; ++i) machines.add (pl (machine (i).name));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "machine", 1 }, "Automat", machines, 3));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "swing", 1 }, "Swing", Range (0.0f, 0.5f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tempo", 1 }, "Tempo (bez DAW)", Range (60.0f, 220.0f, 1.0f), 128.0f,
                                                               Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " BPM"; })));
    ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "run", 1 }, "Graj", false));
    ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "seq", 1 }, "Sekwencer", true));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hannett", 1 }, "Hannett", Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hannettMs", 1 }, "Czas Hannetta", Range (5.0f, 90.0f, 0.1f, 0.6f), 22.0f,
                                                               Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; })));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "plate", 1 }, pl ("Płyta"), Range (0.0f, 1.0f), 0.12f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tape", 1 }, pl ("Taśma"), Range (0.0f, 1.0f), 0.1f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "crush", 1 }, "Bity", Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gated", 1 }, "Bramka", Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gateMs", 1 }, "Czas bramki", Range (80.0f, 600.0f, 1.0f), 250.0f,
                                                               Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; })));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hedges", 1 }, pl ("Talerze Hedgesa"), Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "squeeze", 1 }, pl ("Ścisk"), Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "parallel", 1 }, pl ("Równoległa"), Range (0.0f, 1.0f), 0.0f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "era", 1 }, "Epoka", juce::StringArray { "Epoka: bez", "Epoka: old school", "Epoka: modern ciemny" }, 0));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "console", 1 }, pl ("Stół"),
                                                                juce::StringArray { pl ("Stół: czysto"), pl ("Stół: Helios"), pl ("Stół: Neve 1073"), pl ("Stół: SSL 4000E"), pl ("Stół: z PRL") }, 0));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "consDrive", 1 }, pl ("Stół: nasycenie"), Range (0.0f, 1.0f), 0.3f, Attr().withStringFromValueFunction (pct)));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "tapeType", 1 }, pl ("Rodzaj taśmy"),
                                                                juce::StringArray { pl ("Taśma: studio 2\""), pl ("Taśma: szpulowiec"), pl ("Taśma: kaseta"), pl ("Taśma: kopia z kopii") }, 0));
    ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "master", 1 }, pl ("Głośność"), Range (0.0f, 1.5f), 0.8f, Attr().withStringFromValueFunction (pct)));

    for (int l = 0; l < kNumLanes; ++l)
    {
        const juce::String n = pl (laneName (l));
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { laneId ("lvl", l), 1 }, n + pl (" – poziom"), Range (0.0f, 1.2f), 0.8f, Attr().withStringFromValueFunction (pct)));
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { laneId ("tune", l), 1 }, n + pl (" – strój"), Range (-12.0f, 12.0f, 0.1f), 0.0f,
                                                                   Attr().withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " pt"; })));
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { laneId ("dec", l), 1 }, n + pl (" – długość"), Range (0.25f, 3.0f, 0.01f, 0.5f), 1.0f,
                                                                   Attr().withStringFromValueFunction ([] (float v, int) { return "x" + juce::String (v, 2); })));
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { laneId ("pan", l), 1 }, n + pl (" – panorama"), Range (-1.0f, 1.0f), 0.0f,
                                                                   Attr().withStringFromValueFunction ([] (float v, int) {
                                                                       const int p = juce::roundToInt (v * 100);
                                                                       return p == 0 ? juce::String ("C") : (p < 0 ? "L" + juce::String (-p) : "P" + juce::String (p)); })));
        ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { laneId ("mute", l), 1 }, n + pl (" – wycisz"), false));
    }
    return { ps.begin(), ps.end() };
}

bool BlokProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BlokProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare ((float) sampleRate, samplesPerBlock);
}

void BlokProcessor::pullParams()
{
    auto& p = engine.p;
    p.machine = juce::jlimit (0, kNumMachines - 1, (int) pMachine->load());
    p.swing = pSwing->load();
    p.seqOn = pSeq->load() > 0.5f;
    p.hannett = pHan->load(); p.hannettMs = pHanMs->load(); p.plate = pPlate->load();
    p.tape = pTape->load(); p.crush = pCrush->load(); p.master = pMaster->load();
    p.gated = pGated->load(); p.gateMs = pGateMs->load(); p.hedges = pHedges->load(); p.squeeze = pSqueeze->load(); p.parallel = pParallel->load();
    p.era = (int) pEra->load(); p.console = (int) pConsole->load(); p.consDrive = pConsDrive->load(); p.tapeType = (int) pTapeType->load();
    for (int l = 0; l < kNumLanes; ++l)
    {
        p.lvl[l] = pLvl[l]->load(); p.tune[l] = pTune[l]->load(); p.dec[l] = pDec[l]->load();
        p.pan[l] = pPan[l]->load(); p.mute[l] = pMute[l]->load() > 0.5f;
    }
}

void BlokProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    pullParams();

    Event evs[256];
    int nev = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn() && nev < 256)
        {
            const int lane = laneForNote (msg.getNoteNumber());
            if (lane >= 0) evs[nev++] = { juce::jlimit (0, n - 1, m.samplePosition), lane, msg.getFloatVelocity() };
        }
    }

    Transport tr;
    bool hostPlay = false;
    double hostBpm = 0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition())
                {
                    hostPlay = true;
                    tr.playing = true; tr.ppq = *ppq; tr.bpm = hostBpm > 0 ? hostBpm : pTempo->load();
                }
        }
    }
    hostPlaying.store (hostPlay);

    const bool run = pRun->load() > 0.5f;
    if (! hostPlay && run)
    {
        if (! wasRunning) internalPpq = 0;
        tr.playing = true; tr.ppq = internalPpq;
        tr.bpm = hostBpm > 0 && wrapperType != wrapperType_Standalone ? hostBpm : (double) pTempo->load();
        internalPpq += (double) n * tr.bpm / (60.0 * sr);
    }
    wasRunning = run && ! hostPlay;

    buffer.clear();
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr)
        engine.process (L, R, n, tr, evs, nev);
    else
    {
        float tmp[4096];
        for (int off = 0; off < n; off += 4096)
        {
            const int k = juce::jmin (4096, n - off);
            engine.process (L + off, tmp, k, tr, off == 0 ? evs : nullptr, off == 0 ? nev : 0);
            for (int i = 0; i < k; ++i) L[off + i] = 0.5f * (L[off + i] + tmp[i]);
        }
    }
    midi.clear();
}

// ------------------------------------------------------------------ ustawienia studia
juce::StringArray BlokProcessor::studioNames()
{
    return { pl ("Sucho, z bliska (Hedges)"), pl ("Hannett: AMS i płyta"), pl ("Talerze Hedgesa („Play For Today”)"), pl ("Bramkowany werbel (lata 80.)"),
             pl ("Ściśnięta szyna"), pl ("Kompresja równoległa (modern)"), pl ("Czysto – wszystko wyłączone"),
             pl ("Strawberry 1979 – brud (Helios + taśma)"), pl ("Leningrad na szpuli (AnTrop)"), pl ("Jarocin z kasety"), pl ("Magnitizdat – kopia z kopii"),
             pl ("Mińsk 2018 (modern ciemny)"), pl ("Mieszkanie w Leningradzie („Gruppa krovi”)") };
}

void BlokProcessor::applyStudio (int index)
{
    //                       hannett, ms, plate, tape, crush, gated, gateMs, hedges, squeeze, parallel, era, console, consDrive, tapeType
    static const float t[13][15] = {
        { 0,   22, .25f, .1f,  0, 0,    250, 0,    .2f,  0,    0, 0, .3f,  0, .8f },
        { .5f, 22, .3f,  .25f, 0, 0,    250, 0,    .15f, 0,    1, 1, .4f,  0, .8f },
        { 0,   22, .2f,  .1f,  0, 0,    250, .7f,  0,    0,    0, 0, .3f,  0, .8f },
        { 0,   22, 0,    .1f,  0, .7f,  250, 0,    .3f,  0,    0, 0, .3f,  0, .8f },
        { 0,   22, .1f,  .15f, 0, 0,    250, 0,    .6f,  0,    0, 0, .3f,  0, .8f },
        { 0,   22, .1f,  .1f,  0, 0,    250, 0,    .2f,  .6f,  0, 0, .3f,  0, .8f },
        { 0,   22, 0,    0,    0, 0,    250, 0,    0,    0,    0, 0, .3f,  0, .8f },
        { .35f,22, .25f, .45f, 0, 0,    250, 0,    .4f,  0,    1, 1, .7f,  0, .85f },
        { 0,   22, .15f, .5f,  0, 0,    250, 0,    .35f, 0,    1, 4, .6f,  1, 1.0f },
        { 0,   22, 0,    .55f, 0, 0,    250, 0,    .5f,  0,    1, 4, .85f, 2, 1.25f },
        { 0,   22, .1f,  .45f, 0, 0,    250, 0,    .3f,  0,    1, 4, .5f,  3, 1.5f },
        { 0,   22, .15f, .2f,  0, 0,    250, 0,    .5f,  .3f,  2, 0, .3f,  2, .95f },
        { 0,   22, .3f,  .35f, 0, 0,    250, 0,    .35f, 0,    1, 4, .4f,  3, 1.4f } };
    if (index < 0 || index >= 13) return;
    static const char* ids[15] = { "hannett", "hannettMs", "plate", "tape", "crush", "gated", "gateMs", "hedges", "squeeze", "parallel", "era", "console", "consDrive", "tapeType", "master" };
    for (int k = 0; k < 15; ++k)
        if (auto* q = apvts.getParameter (ids[k])) q->setValueNotifyingHost (q->convertTo0to1 (t[index][k]));
}

// ------------------------------------------------------------------ wzory
void BlokProcessor::loadLibraryPattern (int index, bool alsoMachine)
{
    const auto& lib = library();
    if (index < 0 || index >= (int) lib.size()) return;
    libraryIndex = index;
    engine.pattern = lib[(size_t) index];
    auto set = [this] (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("swing", lib[(size_t) index].swing);
    set ("tempo", lib[(size_t) index].bpm);
    if (alsoMachine && lib[(size_t) index].machine >= 0) set ("machine", (float) lib[(size_t) index].machine);
}

void BlokProcessor::setStep (int lane, int step, uint8_t v)
{
    if (lane >= 0 && lane < kNumLanes && step >= 0 && step < kMaxSteps)
        engine.pattern.steps[(size_t) lane][(size_t) step] = v;
}

void BlokProcessor::setLength (int len) { engine.pattern.length = juce::jlimit (1, kMaxSteps, len); }

void BlokProcessor::clearPattern()
{
    for (auto& row : engine.pattern.steps) row.fill (0);
}

Pattern BlokProcessor::currentPatternForExport() const
{
    Pattern p = engine.pattern;
    p.swing = pSwing->load();
    p.bpm = pTempo->load();
    return p;
}

// ------------------------------------------------------------------ MIDI
bool BlokProcessor::writeMidi (const juce::File& f, int bars) const
{
    const auto bytes = patternToMidi (currentPatternForExport(), bars);
    f.deleteFile();
    return f.replaceWithData (bytes.data(), bytes.size());
}

juce::File BlokProcessor::writeMidiToTemp (int bars) const
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Blokowisko");
    dir.createDirectory();
    const auto p = currentPatternForExport();
    auto f = dir.getChildFile (juce::String (safeFileName (p.name)) + "_" + juce::String (bars) + "takty_" + juce::String (juce::roundToInt (p.bpm)) + "bpm.mid");
    writeMidi (f, bars);
    return f;
}

int BlokProcessor::exportLibrary (const juce::File& folder) const
{
    folder.createDirectory();
    int ok = 0;
    const auto& lib = library();
    for (size_t i = 0; i < lib.size(); ++i)
    {
        const auto bytes = patternToMidi (lib[i], lib[i].category == "Przejścia" ? 1 : 4);
        auto f = folder.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + "_" + juce::String (safeFileName (lib[i].name)) + ".mid");
        if (f.replaceWithData (bytes.data(), bytes.size())) ++ok;
    }
    return ok;
}

// ------------------------------------------------------------------ sample
juce::String BlokProcessor::loadSampleFolder (const juce::File& folder)
{
    if (! folder.isDirectory()) return pl ("Nie znaleziono folderu.");
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    juce::Array<juce::File> files;
    for (const auto& e : juce::RangedDirectoryIterator (folder, true, "*.wav;*.aif;*.aiff;*.flac", juce::File::findFiles))
    {
        files.add (e.getFile());
        if (files.size() > 800) break;
    }
    files.sort();

    auto tokens = [] (const juce::File& f) {
        juce::StringArray t;
        t.addTokens (f.getFileNameWithoutExtension().toLowerCase().replaceCharacters ("-_.()[]0123456789", "                 "), " ", "");
        t.removeEmptyStrings();
        return t;
    };
    auto has = [] (const juce::String& name, std::initializer_list<const char*> words) {
        for (auto* w : words) if (name.contains (w)) return true;
        return false;
    };
    auto tok = [] (const juce::StringArray& t, std::initializer_list<const char*> words) {
        for (auto* w : words) if (t.contains (w)) return true;
        return false;
    };

    std::array<juce::File, kNumLanes> chosen;
    juce::Array<juce::File> toms;
    for (const auto& f : files)
    {
        const auto name = f.getFileNameWithoutExtension().toLowerCase();
        const auto t = tokens (f);
        int lane = -1;
        if (has (name, { "kick", "bassdrum", "bass drum", "stopa" }) || tok (t, { "bd", "kik", "kck" })) lane = BD;
        else if (has (name, { "snare", "werbel" }) || tok (t, { "sd", "sn", "snr" })) lane = SD;
        else if (has (name, { "rim", "stick", "sidestick" }) || tok (t, { "rs", "rm" })) lane = RIM;
        else if (has (name, { "clap", "klask" }) || tok (t, { "cp", "clp" })) lane = CLAP;
        else if (has (name, { "open", "otw" }) || tok (t, { "oh", "ohh", "ohat" })) lane = OH;
        else if (has (name, { "hat", "closed", "hh" }) || tok (t, { "ch", "chh", "hh" })) lane = CH;
        else if (has (name, { "tom", "floor" }) || tok (t, { "lt", "mt", "ht", "tl", "th" })) { toms.add (f); continue; }
        else if (has (name, { "crash", "ride", "cym", "talerz", "splash" }) || tok (t, { "cy", "cr", "rd" })) lane = CYM;
        else if (has (name, { "cow", "perc", "conga", "bongo", "tamb", "clave", "fx", "synare", "shaker", "agogo" }) || tok (t, { "cb", "cl", "ma", "sh" })) lane = SYN;
        if (lane >= 0 && chosen[(size_t) lane] == juce::File()) chosen[(size_t) lane] = f;
    }
    // tomy: niski = "low/lo/lt/floor", wysoki = reszta
    for (const auto& f : toms)
    {
        const auto name = f.getFileNameWithoutExtension().toLowerCase();
        const bool low = name.contains ("low") || name.contains ("floor") || tokens (f).contains ("lo") || tokens (f).contains ("lt");
        const int lane = low ? TOML : TOMH;
        if (chosen[(size_t) lane] == juce::File()) chosen[(size_t) lane] = f;
    }
    if (chosen[TOML] == juce::File() && toms.size() > 0) chosen[TOML] = toms.getLast();
    if (chosen[TOMH] == juce::File() && toms.size() > 0) chosen[TOMH] = toms.getFirst();

    static const float target[kNumLanes] = { .9f, .45f, .75f, .6f, .32f, .7f, .32f, .65f, .32f, .5f };
    int loaded = 0;
    sampleNames.clear();
    for (int l = 0; l < kNumLanes; ++l)
    {
        const auto& f = chosen[(size_t) l];
        if (f == juce::File()) { engine.samples[(size_t) l].store (nullptr); sampleNames.add ("-"); continue; }
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
        if (r == nullptr) { sampleNames.add ("-"); continue; }
        const int len = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 3.0));
        juce::AudioBuffer<float> b ((int) r->numChannels, len);
        r->read (&b, 0, len, 0, true, true);
        auto sd = std::make_unique<SampleData>();
        sd->sr = r->sampleRate;
        sd->data.resize ((size_t) len);
        float pk = 0;
        for (int i = 0; i < len; ++i)
        {
            float s = 0;
            for (int c = 0; c < b.getNumChannels(); ++c) s += b.getSample (c, i);
            s /= (float) juce::jmax (1, b.getNumChannels());
            sd->data[(size_t) i] = s;
            pk = juce::jmax (pk, std::abs (s));
        }
        if (pk > 1e-5f) for (auto& s : sd->data) s *= target[l] / pk;
        engine.samples[(size_t) l].store (sd.get());
        sampleStore.push_back (std::move (sd));
        sampleNames.add (f.getFileNameWithoutExtension());
        ++loaded;
    }
    sampleFolder = folder;
    if (loaded == 0) return pl ("W folderze nie rozpoznałem żadnego sampla (szukam nazw: kick, snare, hat, clap, tom…).");
    return pl ("Wczytano ") + juce::String (loaded) + pl (" z 10 dźwięków z folderu „") + folder.getFileName() + pl ("”.");
}

// ------------------------------------------------------------------ stan
void BlokProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("PATTERN"), nullptr);
    juce::ValueTree pt ("PATTERN");
    const auto& p = engine.pattern;
    pt.setProperty ("name", pl (p.name), nullptr);
    pt.setProperty ("length", p.length, nullptr);
    pt.setProperty ("lib", libraryIndex, nullptr);
    for (int l = 0; l < kNumLanes; ++l)
    {
        juce::String row;
        for (int s = 0; s < kMaxSteps; ++s) row << (int) p.steps[(size_t) l][(size_t) s];
        pt.setProperty ("lane" + juce::String (l), row, nullptr);
    }
    state.appendChild (pt, nullptr);
    state.setProperty ("sampleFolder", sampleFolder.getFullPathName(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void BlokProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.isValid()) return;
    if (auto pt = state.getChildWithName ("PATTERN"); pt.isValid())
    {
        Pattern p;
        p.name = pt.getProperty ("name").toString().toStdString();
        p.length = juce::jlimit (1, kMaxSteps, (int) pt.getProperty ("length", 16));
        libraryIndex = (int) pt.getProperty ("lib", 0);
        for (int l = 0; l < kNumLanes; ++l)
        {
            const auto row = pt.getProperty ("lane" + juce::String (l)).toString();
            for (int s = 0; s < kMaxSteps && s < row.length(); ++s)
                p.steps[(size_t) l][(size_t) s] = (uint8_t) juce::jlimit (0, 2, (int) (row[s] - '0'));
        }
        engine.pattern = p;
        state.removeChild (pt, nullptr);
    }
    const auto folderPath = state.getProperty ("sampleFolder").toString();
    apvts.replaceState (state);
    if (folderPath.isNotEmpty() && juce::File::isAbsolutePath (folderPath) && juce::File (folderPath).isDirectory())
        loadSampleFolder (juce::File (folderPath));
}

juce::AudioProcessorEditor* BlokProcessor::createEditor() { return new BlokEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlokProcessor(); }
