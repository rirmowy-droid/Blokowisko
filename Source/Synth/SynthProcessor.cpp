#include "SynthProcessor.h"
#include "SynthEditor.h"

using namespace bsynth;

namespace
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;
juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }
juce::String secs (float v, int) { return v < 1 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 2) + " s"; }

const char* kIds[] = { "waveA", "waveB", "pw", "octB", "detune", "mixB", "sub", "noise", "fm", "filter", "cutoff", "reso", "fenv", "drive", "keytrack",
                       "fA", "fD", "fS", "fR", "aA", "aD", "aS", "aR", "lfoRate", "lfoPitch", "lfoPwm", "lfoCutoff", "mono", "glide",
                       "ens", "ensMix", "echoSync", "echoFb", "echoMix", "room", "roomMix", "tape", "volume", "console", "consDrive", "tapeType", "era",
                       "key", "prog", "chordLen", "chordRhythm", "bassRhythm", "octave", "sevenths", "layer", "seq", "run", "tempo" };
} // namespace

SynthProcessor::SynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Wyjscie", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLOKSYN", createLayout())
{
    for (auto* id : kIds) prm[id] = apvts.getRawParameterValue (id);
    timerCallback();
    startTimerHz (15);
}

SynthProcessor::~SynthProcessor() { stopTimer(); }

juce::AudioProcessorValueTreeState::ParameterLayout SynthProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    auto f = [&ps] (const char* id, const char* name, Range r, float def, std::function<juce::String (float, int)> fmt) {
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, pl (name), r, def, Attr().withStringFromValueFunction (fmt)));
    };
    auto c = [&ps] (const char* id, const char* name, juce::StringArray items, int def) {
        ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, pl (name), items, def));
    };
    auto b = [&ps] (const char* id, const char* name, bool def) {
        ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, pl (name), def));
    };
    const SynthParams d = presets()[0].p;
    const juce::StringArray waves { pl ("Piła"), pl ("Prostokąt"), pl ("Trójkąt"), "Sinus" };

    c ("waveA", "Oscylator A", waves, d.waveA);
    c ("waveB", "Oscylator B", waves, d.waveB);
    f ("pw", "Szerokość impulsu", Range (0.05f, 0.95f), d.pw, pct);
    f ("octB", "Oktawa B", Range (-2, 2, 1), (float) d.octB, [] (float v, int) { const int o = juce::roundToInt (v); return (o > 0 ? "+" : "") + juce::String (o); });
    f ("detune", "Rozstrojenie", Range (0, 50, 0.1f), d.detune, [] (float v, int) { return juce::String (v, 1) + " ct"; });
    f ("mixB", "Mix B", Range (0, 1), d.mixB, pct);
    f ("sub", "Sub", Range (0, 1), d.sub, pct);
    f ("noise", "Szum", Range (0, 1), d.noise, pct);
    f ("fm", "FM", Range (0, 1), d.fm, pct);
    c ("filter", "Filtr", { pl ("Drabinka 24 dB (Moog)"), pl ("Polivoks 12 dB"), pl ("Gładki 12 dB") }, d.filterType);
    f ("cutoff", "Odcięcie", Range (30, 16000, 0, 0.25f), d.cutoff, [] (float v, int) { return v < 1000 ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000, 1) + " kHz"; });
    f ("reso", "Rezonans", Range (0, 1), d.reso, pct);
    f ("fenv", "Obwiednia filtra", Range (-1, 1), d.fenv, pct);
    f ("drive", "Przester", Range (0, 1), d.drive, pct);
    f ("keytrack", "Śledzenie klawiatury", Range (0, 1), d.keytrack, pct);
    const Range envR (0.001f, 5.0f, 0, 0.3f);
    f ("fA", "Filtr: atak", envR, d.fA, secs); f ("fD", "Filtr: opadanie", envR, d.fD, secs);
    f ("fS", "Filtr: podtrzymanie", Range (0, 1), d.fS, pct); f ("fR", "Filtr: wybrzmienie", envR, d.fR, secs);
    f ("aA", "Głośność: atak", envR, d.aA, secs); f ("aD", "Głośność: opadanie", envR, d.aD, secs);
    f ("aS", "Głośność: podtrzymanie", Range (0, 1), d.aS, pct); f ("aR", "Głośność: wybrzmienie", envR, d.aR, secs);
    f ("lfoRate", "LFO: tempo", Range (0.05f, 15, 0, 0.4f), d.lfoRate, [] (float v, int) { return juce::String (v, 2) + " Hz"; });
    f ("lfoPitch", "LFO: wibrato", Range (0, 1), d.lfoPitch, pct);
    f ("lfoPwm", "LFO: PWM", Range (0, 1), d.lfoPwm, pct);
    f ("lfoCutoff", "LFO: filtr", Range (0, 1), d.lfoCutoff, pct);
    b ("mono", "Mono", d.mono);
    f ("glide", "Poślizg", Range (0, 500, 0, 0.5f), d.glide, [] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; });
    c ("ens", "Chorus", { pl ("Wyłączony"), "Chorus Juno I", "Ensemble (smyczki)", "Chorus Juno II" }, d.ens);
    f ("ensMix", "Chorus: mix", Range (0, 1), d.ensMix, pct);
    c ("echoSync", "Echo: rytm", { "1/8", pl ("1/8 z kropką"), "1/4", pl ("1/4 z kropką"), "1/2" }, d.echoSync);
    f ("echoFb", "Echo: powtórzenia", Range (0, 1.0f), d.echoFb, pct);
    f ("echoMix", "Echo: mix", Range (0, 1), d.echoMix, pct);
    c ("room", "Pogłos", { pl ("Wyłączony"), pl ("Płyta"), "Katedra" }, d.room);
    f ("roomMix", "Pogłos: mix", Range (0, 1), d.roomMix, pct);
    f ("tape", "Taśma", Range (0, 1), d.tape, pct);
    f ("volume", "Głośność", Range (0, 1.5f), d.volume, pct);
    c ("console", "Stół", { "Czysto", "Helios", "Neve 1073", "SSL 4000E", pl ("Z PRL") }, d.console);
    f ("consDrive", "Stół: nasycenie", Range (0, 1), d.consDrive, pct);
    c ("tapeType", "Rodzaj taśmy", { "Studio 2\"", "Szpulowiec", "Kaseta", "Kopia z kopii" }, d.tapeType);
    c ("era", "Epoka", { "Bez", "Old school", "Modern ciemny" }, d.era);

    juce::StringArray keys; for (int k = 0; k < 12; ++k) keys.add (bchords::noteName (k));
    juce::StringArray progs; for (const auto& p : bchords::progressions()) progs.add (pl (p.name));
    juce::StringArray cr; for (int i = 0; i < bchords::kNumChordRhythms; ++i) cr.add (pl (bchords::chordRhythmName (i)));
    juce::StringArray br; for (int i = 0; i < bchords::kNumBassRhythms; ++i) br.add (pl (bchords::bassRhythmName (i)));
    c ("key", "Tonacja", keys, 9);
    c ("prog", "Progresja", progs, 0);
    c ("chordLen", "Długość akordu", { pl ("Pół taktu"), "1 takt", "2 takty" }, 1);
    c ("chordRhythm", "Rytm akordów", cr, 0);
    c ("bassRhythm", "Rytm basu", br, 1);
    c ("octave", "Oktawa akordów", { "-1", "0", "+1" }, 1);
    b ("sevenths", "Septymy", false);
    c ("layer", "Sekwencer gra", { "Akordy", "Bas", "Akordy + bas" }, 0);
    b ("seq", "Sekwencer", false); // domyslnie wylaczony: syntezator gra tylko nuty MIDI, dopoki nie wlaczysz sekwencera
    b ("run", "Graj", false);
    f ("tempo", "Tempo (bez DAW)", Range (60, 200, 1), 120, [] (float v, int) { return juce::String (juce::roundToInt (v)) + " BPM"; });
    return { ps.begin(), ps.end() };
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SynthProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare ((float) sampleRate);
    numOffs = 0; lastTick = -1;
}

bchords::Settings SynthProcessor::chordSettings() const
{
    bchords::Settings s;
    s.key = (int) get ("key"); s.prog = (int) get ("prog"); s.chordLen = (int) get ("chordLen");
    s.chordRhythm = (int) get ("chordRhythm"); s.bassRhythm = (int) get ("bassRhythm");
    s.octave = (int) get ("octave") - 1; s.sevenths = get ("sevenths") > 0.5f;
    return s;
}

juce::StringArray SynthProcessor::currentChordNames() const
{
    juce::StringArray a;
    for (const auto& n : bchords::generate (chordSettings()).names) a.add (pl (n));
    return a;
}

// watek wiadomosci: przelicz sekwencje, gdy zmienia sie ustawienia akordow
void SynthProcessor::timerCallback()
{
    const auto s = chordSettings();
    const int layer = (int) get ("layer");
    const juce::String key = juce::String (s.key) + "|" + juce::String (s.prog) + "|" + juce::String (s.chordLen) + "|" + juce::String (s.chordRhythm)
                             + "|" + juce::String (s.bassRhythm) + "|" + juce::String (s.octave) + "|" + juce::String ((int) s.sevenths) + "|" + juce::String (layer);
    if (key == lastSeqKey) return;
    lastSeqKey = key;
    const auto g = bchords::generate (s);
    auto d = std::make_unique<SeqData>();
    d->len = juce::jmax (1, g.lengthTicks);
    d->stepsPerChord = bchords::stepsPerChord (s);
    if (layer == 0 || layer == 2) for (const auto& e : g.chords) d->ev.push_back ({ e.start, e.len, e.note, e.vel / 127.0f });
    if (layer == 1 || layer == 2) for (const auto& e : g.bass) d->ev.push_back ({ e.start, e.len, e.note, e.vel / 127.0f });
    std::sort (d->ev.begin(), d->ev.end(), [] (const SeqEv& a, const SeqEv& b) { return a.start < b.start; });
    seq.store (d.get());
    seqPool.push_back (std::move (d));
    if (seqPool.size() > 8) seqPool.erase (seqPool.begin());   // stare bufory zyja jeszcze kilkaset ms
}

void SynthProcessor::pullParams()
{
    auto& p = engine.p;
    p.waveA = (int) get ("waveA"); p.waveB = (int) get ("waveB"); p.pw = get ("pw"); p.octB = juce::roundToInt (get ("octB"));
    p.detune = get ("detune"); p.mixB = get ("mixB"); p.sub = get ("sub"); p.noise = get ("noise"); p.fm = get ("fm");
    p.filterType = (int) get ("filter"); p.cutoff = get ("cutoff"); p.reso = get ("reso"); p.fenv = get ("fenv"); p.drive = get ("drive"); p.keytrack = get ("keytrack");
    p.fA = get ("fA"); p.fD = get ("fD"); p.fS = get ("fS"); p.fR = get ("fR");
    p.aA = get ("aA"); p.aD = get ("aD"); p.aS = get ("aS"); p.aR = get ("aR");
    p.lfoRate = get ("lfoRate"); p.lfoPitch = get ("lfoPitch"); p.lfoPwm = get ("lfoPwm"); p.lfoCutoff = get ("lfoCutoff");
    const bool mono = get ("mono") > 0.5f;
    if (mono != p.mono) engine.panic();
    p.mono = mono; p.glide = get ("glide");
    p.ens = (int) get ("ens"); p.ensMix = get ("ensMix"); p.echoSync = (int) get ("echoSync"); p.echoFb = get ("echoFb"); p.echoMix = get ("echoMix");
    p.room = (int) get ("room"); p.roomMix = get ("roomMix"); p.tape = get ("tape"); p.volume = get ("volume");
    p.console = (int) get ("console"); p.consDrive = get ("consDrive"); p.tapeType = (int) get ("tapeType"); p.era = (int) get ("era");
}

void SynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    pullParams();

    struct Ev { int off; int type; int note; float vel; }; // type: 1 on, 0 off, 2 wszystko off
    Ev evs[512]; int ne = 0;
    auto add = [&] (int off, int type, int note, float vel) { if (ne < 512) evs[ne++] = { juce::jlimit (0, n - 1, off), type, note, vel }; };

    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) add (m.samplePosition, 1, msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) add (m.samplePosition, 0, msg.getNoteNumber(), 0);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) add (m.samplePosition, 2, 0, 0);
    }

    // transport
    bool playing = false; double ppq = 0, bpm = get ("tempo"), hostBpm = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) { playing = true; ppq = *q; if (hostBpm > 0) bpm = hostBpm; }
        }
    const bool run = get ("run") > 0.5f;
    bool internal = false;
    if (! playing && run)
    {
        internal = true;
        if (! wasRunning) internalPpq = 0;
        playing = true; ppq = internalPpq;
        if (hostBpm > 0 && wrapperType != wrapperType_Standalone) bpm = hostBpm;
        internalPpq += n * bpm / (60.0 * sr);
    }
    wasRunning = internal;

    // GRAJ zawsze gra progresje; z transportem DAW tylko po wlaczeniu sekwencera
    const bool seqOn = get ("seq") > 0.5f || internal;
    auto flushOffs = [&] (int off) { for (int i = 0; i < numOffs; ++i) add (off, 0, offs[(size_t) i].note, 0); numOffs = 0; };

    if (seqOn && playing)
        if (auto* d = seq.load())
        {
            const double tpp = bchords::kPpq;
            const double t0 = ppq * tpp, t1 = t0 + n * bpm / 60.0 * tpp / sr;
            const double samplesPerTick = sr * 60.0 / (bpm * tpp);
            if (lastTick >= 0 && std::abs (t0 - lastTick) > 2.0) flushOffs (0); // skok transportu
            // wylaczenia
            for (int i = 0; i < numOffs;)
            {
                if (offs[(size_t) i].endTick < t1) { add ((int) ((offs[(size_t) i].endTick - t0) * samplesPerTick), 0, offs[(size_t) i].note, 0); offs[(size_t) i] = offs[(size_t) --numOffs]; }
                else ++i;
            }
            // wlaczenia (petla dlugosci d->len)
            const long long loopStart = (long long) std::floor (t0 / d->len);
            for (long long L = loopStart; L * d->len < t1; ++L)
                for (const auto& e : d->ev)
                {
                    const double ts = (double) (L * d->len + e.start);
                    if (ts < t0 || ts >= t1) continue;
                    const int off = (int) ((ts - t0) * samplesPerTick);
                    add (off, 1, e.note, e.vel);
                    if (numOffs < (int) offs.size()) offs[(size_t) numOffs++] = { ts + e.len, e.note };
                }
            curChord.store ((int) (std::fmod (t0, (double) d->len) / (d->stepsPerChord * bchords::kStep)));
            lastTick = t1;
        }
    if (! (seqOn && playing))
    {
        if (wasPlaying || numOffs > 0) flushOffs (0);
        curChord.store (-1); lastTick = -1;
    }
    wasPlaying = seqOn && playing;

    std::sort (evs, evs + ne, [] (const Ev& a, const Ev& b) { return a.off < b.off || (a.off == b.off && a.type == 0 && b.type != 0); });

    buffer.clear();
    auto* L = buffer.getWritePointer (0);
    float tmpR[4096];
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    int pos = 0, ei = 0;
    while (pos < n)
    {
        while (ei < ne && evs[ei].off <= pos)
        {
            const auto& e = evs[ei++];
            if (e.type == 1) engine.noteOn (e.note, e.vel); else if (e.type == 0) engine.noteOff (e.note); else engine.allOff();
        }
        int next = ei < ne ? juce::jmax (pos + 1, evs[ei].off) : n;
        next = juce::jmin (next, pos + 4096);
        engine.render (L + pos, R != nullptr ? R + pos : tmpR, next - pos, bpm);
        if (R == nullptr) for (int i = 0; i < next - pos; ++i) L[pos + i] = 0.5f * (L[pos + i] + tmpR[i]);
        pos = next;
    }
    midi.clear();
}

// ------------------------------------------------------------------ presety
const juce::String SynthProcessor::getProgramName (int i)
{
    const auto& ps = presets();
    if (i < 0 || i >= (int) ps.size()) return {};
    return pl (regionName (ps[(size_t) i].region)) + " - " + pl (ps[(size_t) i].name);
}

void SynthProcessor::applyPreset (int index)
{
    const auto& ps = presets();
    if (index < 0 || index >= (int) ps.size()) return;
    currentPreset = index;
    const auto& v = ps[(size_t) index].p;
    auto set = [this] (const char* id, float x) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (x)); };
    set ("waveA", (float) v.waveA); set ("waveB", (float) v.waveB); set ("pw", v.pw); set ("octB", (float) v.octB); set ("detune", v.detune);
    set ("mixB", v.mixB); set ("sub", v.sub); set ("noise", v.noise); set ("fm", v.fm);
    set ("filter", (float) v.filterType); set ("cutoff", v.cutoff); set ("reso", v.reso); set ("fenv", v.fenv); set ("drive", v.drive); set ("keytrack", v.keytrack);
    set ("fA", v.fA); set ("fD", v.fD); set ("fS", v.fS); set ("fR", v.fR);
    set ("aA", v.aA); set ("aD", v.aD); set ("aS", v.aS); set ("aR", v.aR);
    set ("lfoRate", v.lfoRate); set ("lfoPitch", v.lfoPitch); set ("lfoPwm", v.lfoPwm); set ("lfoCutoff", v.lfoCutoff);
    set ("mono", v.mono ? 1.0f : 0.0f); set ("glide", v.glide);
    set ("ens", (float) v.ens); set ("ensMix", v.ensMix); set ("echoSync", (float) v.echoSync); set ("echoFb", v.echoFb); set ("echoMix", v.echoMix);
    set ("room", (float) v.room); set ("roomMix", v.roomMix); set ("tape", v.tape); set ("volume", v.volume);
    set ("console", (float) v.console); set ("consDrive", v.consDrive); set ("tapeType", (float) v.tapeType); set ("era", (float) v.era);
    if (ps[(size_t) index].mono) set ("layer", 1.0f); // mono = linia basu / melodii
}

// ------------------------------------------------------------------ MIDI
bool SynthProcessor::writeMidi (const juce::File& f, int what) const
{
    const auto bytes = bchords::toMidi (chordSettings(), what, get ("tempo"));
    f.deleteFile();
    return f.replaceWithData (bytes.data(), bytes.size());
}

juce::File SynthProcessor::writeMidiToTemp (int what) const
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Blokowisko Synth");
    dir.createDirectory();
    const auto s = chordSettings();
    const auto& pr = bchords::progressions()[(size_t) juce::jlimit (0, (int) bchords::progressions().size() - 1, s.prog)];
    auto f = dir.getChildFile (juce::String (blok::safeFileName (pr.name)) + "_" + bchords::noteName (s.key) + "_" + (what == 0 ? "akordy" : (what == 1 ? "bas" : "akordy_bas")) + ".mid");
    writeMidi (f, what);
    return f;
}

int SynthProcessor::exportLibrary (const juce::File& folder) const
{
    folder.createDirectory();
    int ok = 0;
    auto base = chordSettings();
    for (size_t p = 0; p < bchords::progressions().size(); ++p)
    {
        auto s = base; s.prog = (int) p;
        const auto name = juce::String (p + 1).paddedLeft ('0', 2) + "_" + juce::String (blok::safeFileName (bchords::progressions()[p].name)) + "_" + bchords::noteName (s.key);
        for (int what = 0; what < 2; ++what)
        {
            const auto bytes = bchords::toMidi (s, what, get ("tempo"));
            if (folder.getChildFile (name + (what ? "_bas.mid" : "_akordy.mid")).replaceWithData (bytes.data(), bytes.size())) ++ok;
        }
    }
    return ok;
}

// ------------------------------------------------------------------ stan
void SynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void SynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.isValid()) return;
        currentPreset = (int) state.getProperty ("preset", 0);
        apvts.replaceState (state);
    }
}

juce::AudioProcessorEditor* SynthProcessor::createEditor() { return new SynthEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthProcessor(); }
