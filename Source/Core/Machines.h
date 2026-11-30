// Blokowisko - modele automatow perkusyjnych (synteza, bez sampli)
//
// Kazdy instrument to suma prostych blokow, tak jak w obwodach analogowych:
//  ton (oscylator z obwiednia wysokosci, jak mostek T w TR-808), drugi ton,
//  szum przez filtr, "metal" (6 oscylatorow prostokatnych jak hi-hat 808/606),
//  klask (kilka krotkich wybuchow szumu) i trzask ataku.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace blok
{
constexpr int kNumLanes = 10;
enum Lane { BD = 0, RIM, SD, CLAP, CH, TOML, OH, TOMH, CYM, SYN };

// Nuty MIDI (General MIDI tam, gdzie sie da)
constexpr std::array<int, kNumLanes> kLaneNote { 36, 37, 38, 39, 42, 43, 46, 48, 49, 50 };

inline const char* laneName (int lane)
{
    static const char* n[kNumLanes] = { "Stopa", "Obręcz", "Werbel", "Klask", "Hi-hat zamk.",
                                        "Tom niski", "Hi-hat otw.", "Tom wysoki", "Talerz", "Efekt" };
    return n[lane];
}

struct VoiceDef
{
    float f1 = 60;          // ton glowny [Hz]
    float pitchAmt = 0;     // ile razy wyzej startuje ton (ujemne = sweep w gore)
    float pitchMs = 10;     // czas opadania wysokosci
    float toneMs = 0;       // czas zaniku tonu (0 = brak tonu)
    int   shape = 0;        // 0 sinus, 1 trojkat, 2 "zjedzony" prostokat
    float f2 = 0, tone2Mix = 0;      // drugi ton (werbel 808: 2 mostki T)
    float noiseMix = 0, noiseMs = 0; // szum
    float noiseHp = 20, noiseLp = 16000;
    float noiseBp = 0, noiseQ = 0.7f; // >0 = filtr pasmowy zamiast hp/lp
    float noiseSweep = 0;            // opadanie filtra szumu (Synare)
    float metalMix = 0, metalMs = 0, metalBp = 8000, metalScale = 1.0f; // metalScale 0 = krowi dzwonek (f1 i 1.48*f1)
    float clickMix = 0;
    int   clapBursts = 0;
    float drive = 0;
    float gain = 1;
};

struct MachineDef
{
    const char* name;
    const char* blurb;
    std::array<VoiceDef, kNumLanes> v;
    float ageLp = 16000;     // starzenie / ciemnosc calosci
    float drive = 0;         // przester calego automatu
    bool  usesSamples = false;
};

constexpr int kNumMachines = 8;

inline const MachineDef& machine (int idx)
{
    static const MachineDef defs[kNumMachines] = {
    // 0 ---------------------------------------------------------------- CR-78
    { "Kompurytm 78", "Organowy automat z 1978 r. (styl Roland CR-78). Krótkie, drewniane, „kabaretowe” dźwięki. Ultravox, wczesne OMD, Blondie.",
      {{
        { 64, 0.45f, 7, 150, 0, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.05f, 0, 0.05f, 1 },          // BD
        { 1050, 0.1f, 2, 14, 0, 620,.5f, .2f,8, 1500,9000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },          // RIM
        { 245, 0.25f, 6, 55, 0, 0,0, .75f,105, 2200,7500,0,.7f,0, 0,0,8000,1, 0.05f,0,0.05f,1 },       // SD
        { 0,0,0,0,0, 0,0, 1,38, 5200,12000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },                             // maraca/guiro
        { 0,0,0,0,0, 0,0, 1,32, 7200,14000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },                             // CH (szum)
        { 172, 0.12f, 8, 140, 0, 0,0, .05f,30, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },                // konga nisko
        { 0,0,0,0,0, 0,0, 1,210, 6800,14000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },                            // OH
        { 330, 0.12f, 6, 110, 0, 0,0, .05f,25, 600,5000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },                // bongo
        { 0,0,0,0,0, 0,0, .7f,900, 4500,13000,0,.7f,0, .5f,700,6500,1, 0,0,0,1 },                      // talerz
        { 0,0,0,0,0, 0,0, 0,0, 20,16000,0,.7f,0, 1,110,4800,1.6f, 0,0,0.1f,1 },                         // "metal beat"
      }}, 9500, 0.12f },

    // 1 ---------------------------------------------------------------- DR-55
    { "Doktor 55", "Malutki automat z 1980 r. (styl Boss DR-55) - pierwszy „Doktor Avalanche” Sisters of Mercy. Surowy, przemysłowy.",
      {{
        { 58, 0.9f, 9, 230, 0, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.12f,0,0.35f,1 },
        { 1250, 0.15f, 2, 16, 2, 0,0, .2f,10, 1500,9000,0,.7f,0, 0,0,8000,1, 0,0,0.3f,1 },
        { 205, 0.35f, 7, 60, 0, 0,0, .8f,140, 1300,6500,0,.7f,0, 0,0,8000,1, 0.05f,0,0.3f,1 },
        { 0,0,0,0,0, 0,0, 1,160, 0,0,1100,1.4f,0, 0,0,8000,1, 0,3,0.2f,1 },
        { 0,0,0,0,0, 0,0, 1,42, 6000,12000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },
        { 100, 0.5f, 14, 230, 0, 0,0, .08f,40, 300,3000,0,.7f,0, 0,0,8000,1, 0,0,0.2f,1 },
        { 0,0,0,0,0, 0,0, 1,220, 5600,12000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },
        { 160, 0.5f, 12, 190, 0, 0,0, .08f,30, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0.2f,1 },
        { 0,0,0,0,0, 0,0, 1,800, 4000,11000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },
        { 900, 0.3f, 4, 40, 2, 0,0, .3f,30, 2000,9000,0,.7f,0, 0,0,8000,1, .2f,0,0.4f,1 },
      }}, 7200, 0.3f },

    // 2 ---------------------------------------------------------------- TR-606
    { "Drumatyk 606", "Analogowy automat z 1981 r. (styl TR-606). Suchy, jasny, ostry hi-hat. Sisters of Mercy, OMD, Big Black.",
      {{
        { 57, 1.5f, 6, 210, 0, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.3f,0,0.1f,1 },
        { 1500, 0.1f, 2, 12, 0, 520,.4f, .15f,8, 1500,9000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },
        { 225, 0.4f, 5, 70, 0, 385,.5f, .6f,120, 2000,10000,0,.7f,0, 0,0,8000,1, 0.1f,0,0.1f,1 },
        { 0,0,0,0,0, 0,0, 1,180, 0,0,1200,1.5f,0, 0,0,8000,1, 0,3,0,1 },
        { 0,0,0,0,0, 0,0, 0,0, 20,16000,0,.7f,0, 1,34,9200,1, 0,0,0,1 },
        { 110, 0.45f, 12, 210, 0, 0,0, .05f,25, 300,3000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, 0,0, 20,16000,0,.7f,0, 1,260,9000,1, 0,0,0,1 },
        { 170, 0.45f, 10, 170, 0, 0,0, .05f,20, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, .35f,900, 5000,14000,0,.7f,0, 1,900,7000,1, 0,0,0,1 },
        { 540, 0,0, 0, 2, 0,0, 0,0, 20,16000,0,.7f,0, 1,90,2700,0.0f, 0,0,0.1f,1 },   // dzwonek
      }}, 14000, 0.05f },

    // 3 ---------------------------------------------------------------- TR-808
    { "Osiemsetka", "Analogowy klasyk z 1980 r. (styl TR-808). Długi dół, klask, krowi dzwonek. Molchat Doma, Cocteau Twins, późniejszy Doktor Avalanche.",
      {{
        { 50, 1.1f, 13, 520, 0, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.12f,0,0,1 },
        { 1700, 0.05f, 1, 10, 0, 480,.6f, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.2f,0,0.4f,1 },
        { 182, 0.3f, 6, 110, 0, 334,.6f, .55f,165, 1500,9500,0,.7f,0, 0,0,8000,1, 0.05f,0,0,1 },
        { 0,0,0,0,0, 0,0, 1,210, 0,0,1050,1.6f,0, 0,0,8000,1, 0,3,0,1 },
        { 0,0,0,0,0, 0,0, 0,0, 20,16000,0,.7f,0, 1,42,8000,1, 0,0,0,1 },
        { 92, 0.35f, 18, 380, 0, 0,0, .06f,30, 300,3000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, 0,0, 20,16000,0,.7f,0, 1,380,8000,1, 0,0,0,1 },
        { 155, 0.35f, 14, 300, 0, 0,0, .06f,25, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, .2f,1200, 5000,15000,0,.7f,0, 1,1300,6200,1, 0,0,0,1 },
        { 540, 0,0, 0, 2, 0,0, 0,0, 20,16000,0,.7f,0, 1,120,2600,0.0f, 0,0,0.1f,1 },   // krowi dzwonek
      }}, 15000, 0.0f },

    // 4 ---------------------------------------------------------------- Synare (Joy Division)
    { "Syntezator Morrisa", "Bębny syntezatorowe z 1978 r. (styl Synare 3, Stephen Morris, „Unknown Pleasures”). Syczący werbel i zjeżdżające „pew”.",
      {{
        { 56, 2.6f, 55, 320, 1, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.1f,0,0.15f,1 },
        { 820, 1.2f, 30, 70, 1, 0,0, .2f,40, 2000,9000,0,.7f,0, 0,0,8000,1, 0,0,0.2f,1 },
        { 190, 0.8f, 25, 45, 1, 0,0, 1,290, 3200,13000,0,.7f,0.6f, 0,0,8000,1, 0.05f,0,0.05f,1 },  // syk "She's Lost Control"
        { 0,0,0,0,0, 0,0, 1,330, 0,0,2600,1.2f,0.8f, 0,0,8000,1, 0,0,0.1f,1 },                     // spray
        { 0,0,0,0,0, 0,0, 1,45, 8000,15000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 78, 2.4f, 170, 520, 1, 0,0, .12f,80, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0.2f,1 },      // "pew" nisko
        { 0,0,0,0,0, 0,0, 1,420, 7000,15000,0,.7f,0.3f, 0,0,8000,1, 0,0,0,1 },
        { 135, 2.4f, 150, 420, 1, 0,0, .12f,60, 500,5000,0,.7f,0, 0,0,8000,1, 0,0,0.2f,1 },     // "pew" wysoko
        { 0,0,0,0,0, 0,0, 1,1000, 4000,13000,0,.7f,0.4f, 0,0,8000,1, 0,0,0,1 },
        { 62, 9.0f, 260, 760, 1, 0,0, .2f,300, 1000,8000,0,.7f,0.5f, 0,0,8000,1, 0,0,0.25f,1 },  // "stado golebi"
      }}, 13000, 0.1f },

    // 5 ---------------------------------------------------------------- Formanta UDS
    { "Formanta UDS", "Radziecki syntezator perkusyjny z 1986 r. z fabryki Polivoksa. Brudny, „wojskowy”, z pazurem.",
      {{
        { 47, 2.2f, 24, 400, 1, 0,0, .05f,20, 1000,6000,0,.7f,0, 0,0,8000,1, 0.15f,0,0.55f,1 },
        { 900, 0.5f, 6, 30, 2, 0,0, .3f,25, 1500,7000,0,.7f,0, 0,0,8000,1, 0.1f,0,0.6f,1 },
        { 168, 0.9f, 14, 80, 1, 0,0, .7f,230, 800,5200,0,.7f,0.2f, 0,0,8000,1, 0.1f,0,0.6f,1 },
        { 0,0,0,0,0, 0,0, 1,200, 0,0,950,1.1f,0, 0,0,8000,1, 0,4,0.5f,1 },
        { 0,0,0,0,0, 0,0, 1,60, 0,0,6200,1.6f,0, 0,0,8000,1, 0,0,0.3f,1 },
        { 74, 1.6f, 90, 450, 1, 0,0, .25f,120, 300,3500,0,.7f,0, 0,0,8000,1, 0.1f,0,0.5f,1 },
        { 0,0,0,0,0, 0,0, 1,400, 0,0,5800,1.4f,0, 0,0,8000,1, 0,0,0.3f,1 },
        { 128, 1.6f, 80, 380, 1, 0,0, .25f,100, 400,4500,0,.7f,0, 0,0,8000,1, 0.1f,0,0.5f,1 },
        { 0,0,0,0,0, 0,0, .8f,1100, 3500,10000,0,.7f,0, .4f,900,5000,1.3f, 0,0,0.4f,1 },
        { 300, -0.65f, 220, 420, 2, 0,0, .35f,300, 1500,9000,0,.7f,-0.5f, 0,0,8000,1, 0,0,0.6f,1 }, // sweep w gore
      }}, 9000, 0.35f },

    // 6 ---------------------------------------------------------------- Vermona DRM
    { "Vermona NRD", "Analogowy automat z NRD z 1987 r. (styl Vermona DRM), „808 bloku wschodniego”. Okrągła stopa, miękkie hi-haty.",
      {{
        { 55, 0.9f, 15, 390, 0, 0,0, 0,0, 20,16000,0,.7f,0, 0,0,8000,1, 0.08f,0,0.05f,1 },
        { 1400, 0.1f, 2, 13, 0, 560,.5f, .1f,6, 1500,9000,0,.7f,0, 0,0,8000,1, 0,0,0.1f,1 },
        { 192, 0.35f, 7, 95, 0, 292,.5f, .5f,160, 1800,8000,0,.7f,0, 0,0,8000,1, 0.05f,0,0.05f,1 },
        { 0,0,0,0,0, 0,0, 1,190, 0,0,1200,1.4f,0, 0,0,8000,1, 0,3,0,1 },
        { 0,0,0,0,0, 0,0, .35f,40, 6000,12000,0,.7f,0, .8f,45,7400,0.92f, 0,0,0,1 },
        { 100, 0.5f, 15, 300, 0, 0,0, .05f,25, 300,3000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, .35f,300, 6000,12000,0,.7f,0, .8f,320,7400,0.92f, 0,0,0,1 },
        { 160, 0.5f, 12, 240, 0, 0,0, .05f,20, 400,4000,0,.7f,0, 0,0,8000,1, 0,0,0,1 },
        { 0,0,0,0,0, 0,0, .3f,950, 4500,12000,0,.7f,0, 1,950,6000,0.92f, 0,0,0,1 },
        { 560, 0,0, 0, 2, 0,0, 0,0, 20,16000,0,.7f,0, 1,110,2800,0.0f, 0,0,0.1f,1 },
      }}, 11000, 0.08f },

    // 7 ---------------------------------------------------------------- Sampler
    { "Twoje sample", "Wczytaj folder z WAV-ami (np. DMX, LinnDrum, Yamaha RX-11). Wtyczka sama dopasuje pliki po nazwach: kick, snare, rim, clap, hat, tom, crash…",
      {{}}, 16000, 0.0f, true },
    };
    return defs[std::clamp (idx, 0, kNumMachines - 1)];
}
} // namespace blok
