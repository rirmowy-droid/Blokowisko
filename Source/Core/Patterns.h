// Blokowisko - biblioteka rytmow post-punkowych
// Zapis: jeden wiersz na instrument, 'x' = uderzenie, 'X' = akcent, '.' = pauza.
// Kroki to szesnastki. To rytmy "w stylu" - grooveow nie da sie zastrzec, ale
// nazwy zespolow sa tu tylko jako wskazowka, skad pochodzi dany typ rytmu.
#pragma once
#include "Machines.h"
#include <array>
#include <cstring>
#include <string>
#include <vector>

namespace blok
{
constexpr int kMaxSteps = 32;

struct Pattern
{
    std::string name, category, hint;
    int length = 16;
    float bpm = 120;
    float swing = 0;       // 0..0.5 (czesc szesnastki)
    int machine = -1;      // sugerowany automat (-1 = bez zmiany)
    std::array<std::array<uint8_t, kMaxSteps>, kNumLanes> steps {}; // 0, 1 = zwykle, 2 = akcent
};

struct PatternSrc
{
    const char* name; const char* category; const char* hint;
    float bpm, swing; int machine;
    const char* rows[kNumLanes]; // BD RIM SD CLAP CH TOML OH TOMH CYM SYN
};

inline Pattern parsePattern (const PatternSrc& s)
{
    Pattern p;
    p.name = s.name; p.category = s.category; p.hint = s.hint;
    p.bpm = s.bpm; p.swing = s.swing; p.machine = s.machine;
    int len = 0;
    for (int l = 0; l < kNumLanes; ++l)
    {
        const char* r = s.rows[l];
        if (r == nullptr) continue;
        int n = (int) std::strlen (r);
        len = std::max (len, std::min (n, kMaxSteps));
        for (int i = 0; i < n && i < kMaxSteps; ++i)
            p.steps[(size_t) l][(size_t) i] = r[i] == 'X' ? 2 : (r[i] == 'x' ? 1 : 0);
    }
    p.length = std::max (len, 1);
    return p;
}

#define BL_ nullptr
inline const std::vector<Pattern>& library()
{
    static const PatternSrc src[] = {
    // ---------------------------------------------------------------- PODSTAWY
    { "Zimna fala – prosto", "Podstawy", "Stopa na raz, werbel na dwa i cztery, ósemki. Szkielet 90% zimnej fali.", 128, 0, -1,
      { "x...x...x...x...", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Motorik", "Podstawy", "Krautrockowa „autostrada” (Neu!, Ploho). Pcha do przodu bez końca.", 132, 0, -1,
      { "x...x.x.x...x.x.", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Dyskoteka w bloku", "Podstawy", "Stopa na każdą ćwierćnutę, otwarty hi-hat na „i”. Taneczny doomer (Molchat Doma).", 132, 0, 3,
      { "x...x...x...x...", BL_, "....X.......X...", "....x.......x...", "xx.xxx.xxx.xxx.x", BL_, "..x...x...x...x.", BL_, BL_, BL_ } },
    { "Połowa tempa", "Podstawy", "Ciężki half-time: werbel tylko na trzy. Wolne, przytłoczone numery (Ploho, Lebanon Hanover).", 90, 0, -1,
      { "x.......x.x.....", BL_, "........X.......", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Dwa kroki punk", "Podstawy", "Szybki punkowy „two-beat”: stopa i werbel na przemian.", 168, 0, -1,
      { "x...x...x...x...", BL_, "..X...X...X...X.", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },

    // ---------------------------------------------------------------- WIELKA BRYTANIA
    { "Tomy w podłogę", "UK 1979-82", "Bębny prowadzone na tomach zamiast werbla (Joy Division „Atrocity Exhibition”).", 138, 0, -1,
      { "x.....x.x.......", BL_, "........X.......", BL_, BL_, "x.x.x.x.x.x.x.x.", BL_, "..x...x...x.x.x.", BL_, BL_ } },
    { "Syk i pew", "UK 1979-82", "Mechaniczny bit Morrisa: syczący werbel i zjeżdżający syntezator („She's Lost Control”). Najlepiej z automatem Morrisa.", 142, 0, 4,
      { "x.x.....x.x.....", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, "......x.......x." } },
    { "Las o północy", "UK 1979-82", "Równe ósemki, bez ozdobników, dużo miejsca na bas i gitarę (The Cure „A Forest”).", 144, 0, -1,
      { "x.......x.......", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Funk z fabryki", "UK 1979-82", "Połamany, taneczny i suchy (Gang of Four, A Certain Ratio). Werbel z „duchami”.", 118, 0.12f, -1,
      { "x..x..x...x..x..", BL_, "....X..x....X..x", BL_, "x.xxx.xxx.xxx.xx", BL_, BL_, BL_, BL_, BL_ } },
    { "Galop Doktora", "UK 1979-82", "Gotycki galop automatu: stopa w szesnastkach, wszystko równo jak w maszynie (Sisters of Mercy).", 150, 0, 2,
      { "x.xxx.xxx.xxx.xx", BL_, "....X.......X...", BL_, "xxxxxxxxxxxxxxxx", BL_, BL_, BL_, BL_, BL_ } },
    { "Dub w piwnicy", "UK 1979-82", "One drop: stopa i obręcz razem na trzy, puste „raz” (PiL „Metal Box”, The Ruts, The Slits).", 140, 0.08f, -1,
      { "........x.......", "........X.......", BL_, BL_, "x.x.x.x.x.x.x.x.", BL_, "..x.......x.....", BL_, BL_, BL_ } },
    { "Pręt ze światła", "UK 1979-82", "Synkopowana stopa jak w Talking Heads „Remain in Light”.", 124, 0.1f, -1,
      { "x..x..x.x..x..x.", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, "x.......x......." } },
    { "Kompurytm Rock 1", "UK 1979-82", "Fabryczny „Rock” z automatu organowego, jak w Ultravox „Vienna” i wczesnym OMD.", 120, 0, 0,
      { "x.......x.x.....", BL_, "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, ".x.x.x.x.x.x.x.x" } },

    // ---------------------------------------------------------------- POLSKA / ZSRR
    { "Marsz zimnej fali", "PRL i ZSRR", "Wojskowy werbel z akcentami, stopa na ćwierćnuty (Siekiera „Nowa Aleksandria”).", 150, 0, -1,
      { "x...x...x...x...", BL_, "X.xx..x.X.xx..x.", BL_, BL_, BL_, BL_, BL_, "X...............", BL_ } },
    { "Grupa krwi", "PRL i ZSRR", "Równy automat z otwartym hi-hatem i klaskiem (Kino lat 80.: Yamaha RX). Wybierz Twoje sample albo Vermonę.", 124, 0, 6,
      { "x...x...x...x...", BL_, "....X.......X...", "....x.......x...", "x.x.x.x.x.x.x.x.", BL_, "..x...x...x...x.", BL_, BL_, BL_ } },
    { "Piwnica Instytutu", "PRL i ZSRR", "Prosty rhythm-box pod bas, jak w nagraniach Nautilusa Pompiliusa z 1986 r.", 112, 0, 1,
      { "x.....x.x.......", "......x.......x.", "....X.......X...", BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Nowe sytuacje", "PRL i ZSRR", "Ostinato i oszczędność: hi-hat w szesnastkach, stopa „x.x” (Republika 1983).", 136, 0, -1,
      { "x.x.....x.x.....", BL_, "....X.......X...", BL_, "xxxxxxxxxxxxxxxx", BL_, BL_, BL_, BL_, BL_ } },
    { "Formanta na zebraniu", "PRL i ZSRR", "Brudny, przemysłowy bit radzieckiego syntezatora perkusyjnego.", 120, 0, 5,
      { "x...x..xx...x...", BL_, "....X.......X...", "....x.......x..x", "x.x.x.x.x.x.x.x.", BL_, BL_, "...........x.x.x", BL_, "x..............." } },

    // ---------------------------------------------------------------- REVIVAL
    { "Doomer 2018", "Revival 2010-26", "Szybki, mechaniczny bit z klaskiem na werblu (Molchat Doma „Etazhi”).", 148, 0, 3,
      { "x...x...x...x...", BL_, "....X.......X...", "....X.......X...", "x.xxx.xxx.xxx.xx", BL_, "..............x.", BL_, BL_, BL_ } },
    { "Sypialnia we Władywostoku", "Revival 2010-26", "Delikatny, domowy automat (Motorama). Mało werbla, dużo hi-hatu.", 130, 0, 2,
      { "x.....x...x.....", "....x.......x...", BL_, BL_, "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Darkwave 8", "Revival 2010-26", "Klasyczny darkwave: stopa „x..x”, klask na dwa i cztery.", 116, 0, 3,
      { "x..x..x.x..x....", BL_, "....X.......X...", "....x.......x...", "x.x.x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },

    // ---------------------------------------------------------------- INNE METRUM
    { "Walc z bloku (3/4)", "Inne metrum", "Ponury walc na 3/4 (12 kroków). Zimna fala też tańczy.", 150, 0, -1,
      { "x...........", BL_, "....x...x...", BL_, "x.x.x.x.x.x.", BL_, BL_, BL_, BL_, BL_ } },
    { "Szóstki (6/8)", "Inne metrum", "Rozkołysane 6/8 na 12 krokach – ballady goth.", 108, 0, -1,
      { "x.....x.....", BL_, "......X.....", BL_, "x.xx.xx.xx.x", BL_, BL_, BL_, BL_, BL_ } },

    // ---------------------------------------------------------------- PRZEJSCIA
    { "Przejście: tomy w dół", "Przejścia", "Jeden takt: tomy od góry do dołu.", 130, 0, -1,
      { "x.......x.......", BL_, "X.x.x.x.........", BL_, BL_, "............xXxX", BL_, "........xXxx....", BL_, BL_ } },
    { "Przejście: werbel 16", "Przejścia", "Werblowe szesnastki z narastaniem.", 130, 0, -1,
      { "x...x...x...x...", BL_, "x.x.x.x.xxxxXXXX", BL_, BL_, BL_, BL_, BL_, BL_, BL_ } },
    { "Przejście: zjazd Synare", "Przejścia", "Jedno długie „pew” na koniec frazy.", 130, 0, 4,
      { "x...x...x.......", BL_, "....X...........", BL_, "x.x.x.x.........", "..........x.x...", BL_, "........x.x.....", BL_, "............X..." } },
    { "Przejście: talerz i cisza", "Przejścia", "Talerz i stopa na raz, potem pustka – klasyczny „stop” w zimnej fali.", 130, 0, -1,
      { "X...............", BL_, BL_, BL_, BL_, BL_, BL_, BL_, "X...............", BL_ } },

    // ---------------------------------------------------------------- DLUGIE (32 kroki)
    { "Dwa takty z odpowiedzią", "Długie (2 takty)", "Takt pytania i takt odpowiedzi z obręczą i otwartym hi-hatem.", 132, 0, -1,
      { "x...x...x...x...x...x...x.x.x...", "..............x...............x.", "....X.......X.......X.......X...", BL_, "x.x.x.x.x.x.x...x.x.x.x.x.x.x...", BL_, "..............x...............x.", BL_, BL_, BL_ } },
    { "Hannett: przestrzeń", "Długie (2 takty)", "Rzadki, „pusty” bit pod opóźnienie Hannetta: dużo ciszy między uderzeniami.", 126, 0, -1,
      { "x.......x.......x.......x.....x.", BL_, "....X...........X.......X.......", BL_, "x...x...x...x...x...x...x...x...", BL_, BL_, "..............x.................", BL_, BL_ } },
    };

    static const std::vector<Pattern> lib = [] {
        std::vector<Pattern> v;
        for (const auto& s : src) v.push_back (parsePattern (s));
        return v;
    }();
    return lib;
}
#undef BL_
} // namespace blok
