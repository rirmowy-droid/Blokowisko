#include "FxProcessor.h"
#include "FxEditor.h"

using namespace blokfx;

namespace
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;
juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }
juce::String bip (float v, int) { const int p = juce::roundToInt (v * 100); return (p > 0 ? "+" : "") + juce::String (p); }

const char* kIds[] = { "comp", "amp", "drive", "bass", "mid", "treble", "cab", "mod", "modRate", "modDepth", "modMix",
                       "echoSync", "echoMs", "echoFb", "echoWow", "echoTone", "echoMix", "room", "roomSize", "roomMix",
                       "doubler", "tape", "out", "era", "lowcut", "micDist", "tapeType", "hiss", "console", "consDrive" };
} // namespace

FxProcessor::FxProcessor()
    : AudioProcessor (BusesProperties().withInput ("Wejscie", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Wyjscie", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLOKFX", createLayout())
{
    for (auto* id : kIds) prm[id] = apvts.getRawParameterValue (id);
}

juce::AudioProcessorValueTreeState::ParameterLayout FxProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    auto f = [&ps] (const char* id, const char* name, Range r, float def, std::function<juce::String (float, int)> fmt) {
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, pl (name), r, def, Attr().withStringFromValueFunction (fmt)));
    };
    auto c = [&ps] (const char* id, const char* name, juce::StringArray items, int def) {
        ps.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, pl (name), items, def));
    };
    const FxParams d = presets()[0].p;

    juce::StringArray amps;
    for (int i = 0; i < kNumAmps; ++i) amps.add (pl (amp (i).name));

    f ("comp", "Kompresja", Range (0, 1), d.comp, pct);
    c ("amp", "Wzmacniacz", amps, d.ampType);
    f ("drive", "Gain", Range (0, 1), d.drive, pct);
    f ("bass", "Bas", Range (-1, 1), d.bass, bip);
    f ("mid", "Środek", Range (-1, 1), d.mid, bip);
    f ("treble", "Góra", Range (-1, 1), d.treble, bip);
    ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "cab", 1 }, pl ("Kolumna"), d.cab));
    c ("mod", "Modulacja", { pl ("Wyłączona"), "Chorus", "Flanger", pl ("Ensemble (smyczki)"), "Wibrato", pl ("Flanger od uderzeń"), "Chorus Juno (BBD)" }, d.modType);
    f ("modRate", "Tempo modulacji", Range (0.05f, 8.0f, 0.01f, 0.4f), d.modRate, [] (float v, int) { return juce::String (v, 2) + " Hz"; });
    f ("modDepth", "Głębia", Range (0, 1), d.modDepth, pct);
    f ("modMix", "Mix modulacji", Range (0, 1), d.modMix, pct);
    c ("echoSync", "Echo: rytm", { "ms", "1/16", "1/8", pl ("1/8 z kropką"), "1/4", pl ("1/4 z kropką"), "1/2" }, d.echoSync);
    f ("echoMs", "Echo: czas", Range (40, 1200, 1, 0.5f), d.echoMs, [] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; });
    f ("echoFb", "Echo: powtórzenia", Range (0, 1.05f), d.echoFb, pct);
    f ("echoWow", "Echo: falowanie", Range (0, 1), d.echoWow, pct);
    f ("echoTone", "Echo: barwa", Range (0, 1), d.echoTone, pct);
    f ("echoMix", "Echo: mix", Range (0, 1), d.echoMix, pct);
    c ("room", "Przestrzeń", { pl ("Wyłączona"), pl ("Pokój"), pl ("Płyta"), "Katedra", pl ("Sprężyna") }, d.roomType);
    f ("roomSize", "Rozmiar", Range (0, 1), d.roomSize, pct);
    f ("roomMix", "Przestrzeń: mix", Range (0, 1), d.roomMix, pct);
    f ("doubler", "Podwojenie", Range (0, 1), d.doubler, pct);
    f ("tape", "Taśma", Range (0, 1), d.tape, pct);
    c ("era", "Epoka", { "Old school", "Modern ciemny", pl ("Modern zespołowy") }, d.era);
    f ("lowcut", "Low cut", Range (20, 400, 1, 0.5f), d.lowCut, [] (float v, int) { return v < 21 ? pl ("wył.") : juce::String (juce::roundToInt (v)) + " Hz"; });
    f ("micDist", "Mikrofon daleki", Range (0, 1), d.micDist, pct);
    c ("tapeType", "Rodzaj taśmy", { "Studio 2\"", "Szpulowiec", "Kaseta", "Kopia z kopii" }, d.tapeType);
    f ("hiss", "Szum taśmy", Range (0, 1), d.hiss, pct);
    c ("console", "Stół", { "Czysto (DAW)", "Helios", "Neve 1073", "SSL 4000E", pl ("Stół z PRL") }, d.console);
    f ("consDrive", "Stół: nasycenie", Range (0, 1), d.consDrive, pct);
    f ("out", "Głośność", Range (-24, 12, 0.1f), d.outDb, [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; });
    return { ps.begin(), ps.end() };
}

bool FxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void FxProcessor::prepareToPlay (double sampleRate, int) { chain.prepare ((float) sampleRate); }

void FxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto& p = chain.p;
    p.comp = get ("comp"); p.ampType = (int) get ("amp"); p.drive = get ("drive");
    p.bass = get ("bass"); p.mid = get ("mid"); p.treble = get ("treble"); p.cab = get ("cab") > 0.5f;
    p.modType = (int) get ("mod"); p.modRate = get ("modRate"); p.modDepth = get ("modDepth"); p.modMix = get ("modMix");
    p.echoSync = (int) get ("echoSync"); p.echoMs = get ("echoMs"); p.echoFb = get ("echoFb"); p.echoWow = get ("echoWow");
    p.echoTone = get ("echoTone"); p.echoMix = get ("echoMix");
    p.roomType = (int) get ("room"); p.roomSize = get ("roomSize"); p.roomMix = get ("roomMix");
    p.doubler = get ("doubler"); p.tape = get ("tape"); p.outDb = get ("out"); p.era = (int) get ("era"); p.lowCut = get ("lowcut"); p.micDist = get ("micDist");
    p.tapeType = (int) get ("tapeType"); p.hiss = get ("hiss"); p.console = (int) get ("console"); p.consDrive = get ("consDrive");

    double bpm = 120;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    if (buffer.getNumChannels() < 2)
    {
        // mono: przetwarzamy w stereo i skladamy z powrotem
        juce::AudioBuffer<float> tmp (2, n);
        tmp.copyFrom (0, 0, buffer, 0, 0, n); tmp.copyFrom (1, 0, buffer, 0, 0, n);
        chain.process (tmp.getWritePointer (0), tmp.getWritePointer (1), n, bpm);
        buffer.copyFrom (0, 0, tmp, 0, 0, n); buffer.addFrom (0, 0, tmp, 1, 0, n); buffer.applyGain (0.5f);
        return;
    }
    if (inCh < 2) buffer.copyFrom (1, 0, buffer, 0, 0, n); // gitara mono -> oba kanaly
    chain.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, bpm);
    for (int ch = 2; ch < outCh; ++ch) buffer.clear (ch, 0, n);
}

const juce::String FxProcessor::getProgramName (int index)
{
    const auto& ps = presets();
    if (index < 0 || index >= (int) ps.size()) return {};
    const auto& x = ps[(size_t) index];
    return pl (regionName (x.region)) + " " + pl (eraName (x.era)) + " - " + pl (x.source) + ": " + pl (x.name);
}

void FxProcessor::applyPreset (int index)
{
    const auto& ps = presets();
    if (index < 0 || index >= (int) ps.size()) return;
    currentPreset = index;
    const FxParams& v = ps[(size_t) index].p;
    auto set = [this] (const char* id, float x) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (x)); };
    set ("comp", v.comp); set ("amp", (float) v.ampType); set ("drive", v.drive); set ("bass", v.bass); set ("mid", v.mid);
    set ("treble", v.treble); set ("cab", v.cab ? 1.0f : 0.0f); set ("mod", (float) v.modType); set ("modRate", v.modRate);
    set ("modDepth", v.modDepth); set ("modMix", v.modMix); set ("echoSync", (float) v.echoSync); set ("echoMs", v.echoMs);
    set ("echoFb", v.echoFb); set ("echoWow", v.echoWow); set ("echoTone", v.echoTone); set ("echoMix", v.echoMix);
    set ("room", (float) v.roomType); set ("roomSize", v.roomSize); set ("roomMix", v.roomMix);
    set ("doubler", v.doubler); set ("tape", v.tape); set ("out", v.outDb); set ("era", (float) v.era); set ("lowcut", v.lowCut); set ("micDist", v.micDist);
    set ("tapeType", (float) v.tapeType); set ("console", (float) v.console); set ("consDrive", v.consDrive); // szum zostaje jak ustawil uzytkownik
}

void FxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void FxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.isValid()) return;
        currentPreset = (int) state.getProperty ("preset", 0);
        apvts.replaceState (state);
    }
}

juce::AudioProcessorEditor* FxProcessor::createEditor() { return new FxEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FxProcessor(); }
