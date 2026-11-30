# Blokowisko

Automat perkusyjny do post-punku i zimnej fali (VST3 + aplikacja bez DAW, Windows).

- **7 syntezowanych automatów** w stylu maszyn z epoki: organowy Kompurytm 78 (CR-78), Doktor 55 (DR-55), Drumatyk 606, Osiemsetka (808), Syntezator Morrisa (Synare 3), radziecka Formanta UDS, NRD-owska Vermona DRM. Brzmienia powstają z syntezy, tak jak w obwodach analogowych, więc nie ma w nich cudzych sampli.
- **Twoje sample**: wskaż folder z WAV-ami (np. DMX, LinnDrum, Yamaha RX-11), a pliki zostaną dopasowane po nazwach.
- **29 rytmów** w 7 kategoriach (UK 1979–82, PRL i ZSRR, revival, przejścia, 3/4 i 6/8), sekwencer 32 kroki z akcentami i swingiem.
- **MIDI do piano rolla**: przeciągnij rytm prosto do FL, zapisz jako .mid albo wyeksportuj całą bibliotekę. Nuty w standardzie GM (stopa 36, werbel 38, hi-hat 42/46…).
- **Studio**: krótki delay w stylu Hannetta (AMS), ciemna płyta, taśma, redukcja bitów.

## Blokowisko FX
Osobna wtyczka efektowa do gitary, basu, syntezatora, bębnów i wokalu: kompresor, 6 wzmacniaczy z kolumną (Jazz Chorus, AC30, Twin, piec z PRL, bas lampowy, konsoleta), chorus / flanger / ensemble / wibrato, echo taśmowe w rytmie utworu, podwojenie (ADT), pokój / płyta / katedra, taśma. Przełącznik epoki **Old school / Modern** i 37 presetów z wyrównaną głośnością w trzech grupach: British, American i Europa Wschodnia.

## Blokowisko Synth
Syntezator do post-punku: 2 oscylatory z FM, 3 filtry (drabinka Mooga, Polivoks, gładki 12 dB), obwiednie, LFO, mono z poślizgiem, chorus / ensemble, echo, pogłos, taśma. 15 presetów (British i Europa Wschodnia, old school i modern). Generator akordów: 15 progresji, 8 rytmów akordów (w tym arpeggia), 5 rytmów basu, voice leading, septymy – gra zsynchronizowany z DAW, a akordy i bas przeciągasz jako MIDI do piano rolla.

## Pobieranie
**[Najnowsze wydanie](../../releases/latest)** → `Blokowisko-Setup.exe`.

## Build
GitHub Actions buduje wersję na Windows przy każdym pushu. Lokalnie: `cmake -S . -B build && cmake --build build --config Release`.

Test silnika bez JUCE (render demo WAV i MIDI): `g++ -O2 -std=c++17 -o test/render test/render.cpp && ./test/render test/out`.

## Licencja
Wtyczka korzysta z JUCE (https://juce.com). Nazwy automatów z epoki służą wyłącznie opisowi stylu; Blokowisko nie jest powiązane z ich producentami.
