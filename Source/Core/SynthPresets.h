// Blokowisko Synth - presety (region x epoka)
#pragma once
#include "SynthCore.h"
#include <vector>

namespace bsynth
{
struct Preset { const char* name; int region; int era; bool mono; const char* hint; SynthParams p; };
inline const char* regionName (int r) { return r == 0 ? "British" : (r == 1 ? "Europa Wschodnia" : "Inne"); }
inline const char* eraName (int e) { return e == 0 ? "Old school (1978–85)" : "Modern (2010–26)"; }

struct B // budowniczy parametrow, zeby presety byly czytelne
{
    SynthParams p;
    B& osc (int a, int b, int octB, float det, float mixB, float pw = 0.5f) { p.waveA = a; p.waveB = b; p.octB = octB; p.detune = det; p.mixB = mixB; p.pw = pw; return *this; }
    B& extra (float sub, float noise, float fm) { p.sub = sub; p.noise = noise; p.fm = fm; return *this; }
    B& filt (int type, float cut, float reso, float env, float drive, float kt = 0.5f) { p.filterType = type; p.cutoff = cut; p.reso = reso; p.fenv = env; p.drive = drive; p.keytrack = kt; return *this; }
    B& fenv (float a, float d, float s, float r) { p.fA = a; p.fD = d; p.fS = s; p.fR = r; return *this; }
    B& aenv (float a, float d, float s, float r) { p.aA = a; p.aD = d; p.aS = s; p.aR = r; return *this; }
    B& lfo (float rate, float pitch, float pwm, float cut) { p.lfoRate = rate; p.lfoPitch = pitch; p.lfoPwm = pwm; p.lfoCutoff = cut; return *this; }
    B& play (bool mono, float glide) { p.mono = mono; p.glide = glide; return *this; }
    B& chr (int console, float drive, int tapeType, int era) { p.console = console; p.consDrive = drive; p.tapeType = tapeType; p.era = era; return *this; }
    B& fx (int ens, float ensMix, int echoSync, float echoFb, float echoMix, int room, float roomMix, float tape, float vol = 0.7f)
    { p.ens = ens; p.ensMix = ensMix; p.echoSync = echoSync; p.echoFb = echoFb; p.echoMix = echoMix; p.room = room; p.roomMix = roomMix; p.tape = tape; p.volume = vol; return *this; }
};

enum { UK = 0, EE = 1, OTHER = 2, OLD = 0, NEW = 1 };
// fale: 0 pila, 1 prostokat, 2 trojkat, 3 sinus | filtr: 0 drabinka 24 dB, 1 Polivoks, 2 SVF | ens: 1 chorus, 2 ensemble
// echo: 0 = 1/8, 1 = 1/8., 2 = 1/4 | przestrzen: 1 plyta, 2 katedra
inline std::vector<Preset> makePresets()
{
    std::vector<Preset> v = {
    { "Smyczki Omni", UK, OLD, false, "ARP Omni z sekcją smyczków – płaszcz pod „Closer” (Joy Division).",
      B().osc (0, 0, 0, 6, .5f).filt (2, 3500, .1f, 0, 0).aenv (.35f, .5f, .9f, 1.2f).fx (2, .9f, 2, .2f, 0, 1, .35f, .15f).p },
    { "Transcendent lead", UK, OLD, true, "Monofoniczny Transcendent 2000, złożony przez Sumnera z zestawu do samodzielnego montażu.",
      B().osc (0, 1, 0, 4, .4f).filt (0, 1200, .35f, .4f, .2f).fenv (.005f, .4f, .3f, .3f).aenv (.01f, .3f, .9f, .3f).play (true, 40).fx (0, 0, 1, .35f, .25f, 1, .25f, .2f).p },
    { "Pro-One bas", UK, OLD, true, "Sequential Pro-One – obok Omni i Transcendenta jeden z syntezatorów na „Closer”.",
      B().osc (0, 1, -1, 0, .5f).filt (0, 600, .3f, .5f, .2f).fenv (.002f, .25f, .1f, .2f).aenv (.002f, .3f, .7f, .15f).play (true, 0).fx (0, 0, 2, 0, 0, 0, 0, .15f).p },
    { "Organy i smyczki RS-09", UK, OLD, false, "Organowo-smyczkowy Roland RS-09, na którym Matthieu Hartley grał na „Seventeen Seconds” (The Cure).",
      B().osc (1, 0, 1, 0, .3f).filt (2, 4500, .1f, 0, 0).aenv (.01f, .3f, 1, .3f).fx (1, .5f, 2, .2f, 0, 1, .3f, .15f).p },
    { "MiniKorg melodia", UK, OLD, true, "Prosty monofoniczny Korg MiniKorg-700S, którego Robert Smith używał na „Seventeen Seconds”.",
      B().osc (0, 1, 0, 3, .3f).filt (2, 1800, .4f, .3f, .1f).fenv (.01f, .5f, .4f, .3f).aenv (.01f, .3f, .85f, .25f).lfo (5.5f, .15f, 0, 0).play (true, 0).fx (0, 0, 0, .3f, .2f, 1, .25f, .15f).p },
    { "Polivoks bas", EE, OLD, true, "Radziecki duofoniczny Polivoks: ostry, przesterowany filtr 12 dB.",
      B().osc (0, 1, -1, 5, .5f).filt (1, 500, .55f, .6f, .6f).fenv (.002f, .2f, .1f, .2f).aenv (.002f, .3f, .8f, .15f).play (true, 20).fx (0, 0, 2, 0, 0, 0, 0, .2f).p },
    { "Polivoks lead", EE, OLD, true, "Piszczący Polivoks z poślizgiem i taśmowym echem.",
      B().osc (0, 0, 0, 12, .5f).filt (1, 1500, .7f, .5f, .5f).fenv (.01f, .4f, .3f, .3f).aenv (.01f, .3f, .9f, .3f).play (true, 60).fx (0, 0, 1, .4f, .3f, 2, .2f, .25f).p },
    { "Organy z domu kultury", EE, OLD, false, "Tranzystorowe organy, jakie stały w salach prób za żelazną kurtyną.",
      B().osc (1, 1, 1, 0, .5f).extra (.3f, 0, 0).filt (2, 6000, .1f, 0, 0).aenv (.005f, .2f, 1, .1f).fx (1, .4f, 2, .2f, 0, 1, .2f, .3f).p },
    { "Cyfrowe dzwonki", EE, OLD, false, "Szklane dzwonki FM z drugiej połowy lat 80., gdy na wschód dotarły cyfrowe syntezatory.",
      B().osc (3, 3, 1, 0, 0).extra (0, 0, .6f).filt (2, 12000, .05f, 0, 0).fenv (.001f, .8f, 0, .8f).aenv (.001f, 1.5f, 0, 1.0f).fx (1, .3f, 2, .3f, .2f, 1, .3f, .1f).p },
    { "Zimny pad PWM", UK, NEW, false, "Pulsujący prostokąt z modulacją szerokości i chorusem – klasyczny pad darkwave.",
      B().osc (1, 0, 0, 8, .4f, .35f).filt (2, 2200, .15f, .1f, 0).aenv (.25f, .5f, .85f, 1.0f).lfo (.3f, 0, .5f, 0).fx (1, .5f, 2, .3f, .1f, 2, .3f, .1f).p },
    { "Ostry lead", UK, NEW, true, "Przesterowana drabinka z poślizgiem pod melodię refrenu.",
      B().osc (0, 1, 0, 6, .4f).filt (0, 2500, .45f, .3f, .4f).fenv (.005f, .3f, .4f, .3f).aenv (.005f, .3f, .9f, .25f).play (true, 30).fx (0, 0, 2, .35f, .25f, 1, .2f, .1f).p },
    { "Bas Grandmother", EE, NEW, true, "Gęsty bas na drabince Mooga – na żywo Molchat Doma grają bas i melodie na Moog Grandmother.",
      B().osc (0, 1, -1, 0, .5f).filt (0, 450, .25f, .45f, .15f).fenv (.002f, .3f, .15f, .2f).aenv (.002f, .3f, .8f, .15f).play (true, 10).fx (0, 0, 2, 0, 0, 0, 0, .15f).p },
    { "Pad Moog One", EE, NEW, false, "Szeroki pad polifoniczny – na żywo Molchat Doma używają też Moog One.",
      B().osc (0, 0, 0, 14, .5f).filt (0, 1600, .15f, .15f, 0).aenv (.4f, .6f, .85f, 1.5f).fx (1, .6f, 2, .3f, 0, 2, .35f, .2f).p },
    { "Doomer arp", EE, NEW, false, "Krótkie, pulsujące dźwięki pod arpeggio i ósemki, z kropkowanym echem.",
      B().osc (1, 1, 0, 6, .3f, .3f).filt (2, 2500, .3f, .3f, 0).fenv (.002f, .15f, .2f, .15f).aenv (.002f, .2f, .3f, .2f).lfo (.2f, 0, .3f, 0).fx (0, 0, 1, .45f, .3f, 1, .25f, .15f).p },
    { "Czysta piła", OTHER, OLD, false, "Punkt wyjścia: jedna piła, otwarty filtr, bez efektów.",
      B().osc (0, 0, 0, 0, 0).filt (0, 8000, .1f, 0, 0).aenv (.005f, .3f, .8f, .3f).fx (0, 0, 2, 0, 0, 0, 0, 0).p },
    // brudne old school i chorus Juno (dopisane na koncu, zeby nie przesuwac numerow w starych projektach)
    { "Omni na taśmie (brud)", UK, OLD, false, "Smyczki Omni dociśnięte na stole i mocno nasycone taśmą 2\" – brud zamiast połysku.",
      B().osc (0, 0, 0, 7, .5f).filt (2, 3000, .1f, 0, .3f).aenv (.3f, .5f, .9f, 1.0f).fx (2, .85f, 2, .2f, 0, 1, .3f, .5f).chr (2, .75f, 0, 1).p },
    { "Polivoks z magnitizdatu", EE, OLD, true, "Przesterowany Polivoks przez stół z PRL i kopię z kopii – ciemno, pływa, gęsto.",
      B().osc (0, 1, 0, 9, .5f).filt (1, 1400, .45f, .35f, .6f).fenv (.002f, .25f, .3f, .2f).aenv (.002f, .3f, .7f, .2f).play (true, 40).fx (0, 0, 1, .4f, .25f, 1, .2f, .45f).chr (4, .8f, 3, 1).p },
    { "Juno I – zimne smyczki", EE, OLD, false, "Chorus jak w Juno-60, tryb I (ok. 0,4 Hz): miękki pad z ciemnym, lekko szumiącym BBD.",
      B().osc (0, 1, 0, 4, .4f, .4f).filt (2, 2600, .1f, .1f, 0).aenv (.25f, .5f, .85f, 1.0f).lfo (.3f, 0, .2f, 0).fx (1, .8f, 2, .2f, 0, 1, .25f, .2f).p },
    { "Juno II – pad z bloku", EE, NEW, false, "Chorus Juno-60, tryb II (ok. 0,6 Hz, głębiej): szeroki, falujący pad pod zimną falę.",
      B().osc (1, 0, 0, 6, .5f, .35f).filt (2, 2000, .15f, .1f, 0).aenv (.3f, .6f, .85f, 1.3f).lfo (.25f, 0, .35f, 0).fx (3, .8f, 2, .3f, .1f, 2, .3f, .15f).p },
    };
    // stol, tasma i pasmo epoki wg regionu (jak w Blokowisko FX); presety z wlasnym .chr() zostaja
    for (auto& x : v)
    {
        if (x.p.era != 0 || x.p.console != 0) continue;
        if (x.region == OTHER) continue;                                         // „Czysta piła” zostaje czysta
        if (x.era == OLD) { x.p.era = 1; x.p.console = x.region == EE ? 4 : 2; x.p.tapeType = x.region == EE ? 1 : 0; }
        else              { x.p.era = 2; x.p.console = 0; x.p.tapeType = x.region == EE ? 2 : 0; }
    }
    return v;
}

#if __has_include("SynthTrims.h")
#include "SynthTrims.h"
#else
inline const std::vector<float> kSynthTrims {};
#endif

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> v = [] {
        auto w = makePresets();
        for (size_t i = 0; i < w.size() && i < kSynthTrims.size(); ++i) w[i].p.volume = kSynthTrims[i];
        return w;
    }();
    return v;
}
} // namespace bsynth
