# Dream Dub Chords Station v11.0
**by sCRAM pROJECT**

![Dream Dub Chords Station v11.0](docs/screenshot.png)


> **Polyphonic Dub Techno Chord Synthesizer, Algorithmic Groove Generator & Multi-Out Analog Dub Station**  
> **Полифонический даб-техно синтезатор аккордов, алгоритмический генератор грувов и многоканальная аналоговая даб-станция**

[English](#english) | [Русский](#русский)

---

## English

### Overview
**Dream Dub Chords Station v11.0** is a cross-platform dub techno synthesizer designed for deep, hypnotic, hardware-inspired chord stabs, evolving polyrhythmic sequences, and authentic dub mixing. Built with a zero-dependency C++ DSP engine, it runs natively on **Linux (x86_64)**, **Windows 11 (x64)**, and legacy **Mac OS X PowerPC (G4 / G5)**.

### Key Features

#### 5 Signature Dub Synthesis Engines (Wavetable & PM Banks)
1. **HEAVENCHORD (Nord G2 `Dub LFOChord Scr`):** 4-voice sawtooth chord stack (`+0, +3, +7, +12` semitones) with a `0.64 Hz` triangle LFO modulating phase/PWM width and a 24 dB/oct resonant ladder filter.
2. **GIRIU DVASIOS (`Polymer Ship Horn -6 st`):** Deep sub-shifted minor horn wavetable (`-6.00 st`) with weighted voice velocities (`+48 / +30 / -18 / -13`) and saturated `565 Hz` Rasp filtering.
3. **BASICNOISE (`Polymer Ship Horn 0 st`):** Concert-pitch (`0.00 st`) foghorn wavetable paired with a `-1` octave sub-oscillator and `503 Hz` Rasp resonance.
4. **DIVE CRAFT (`Polymer Ship Horn + UK780 Punch`):** High-presence `565 Hz` Rasp chord stab tuned to cut through cavernous reverb and tape delay returns.
5. **SPLNCH TAPE (`Phase-4 Dub Chord`):** 4-operator `2:1` ratio Phase Modulation sawtooth engine (`-12, 0, +3, +7` semitones) with phase-shifted carriers (`0°, 0°, -51°, +18°`) and envelope-driven PM index.
*(Plus **Juno-106**, **Raw Hybrid**, and **Random Drift** per-step engine switching).*

#### Algorithmic 128-Step Dub Sequencer & Voice Leading
* **Up to 128 Steps (8 Bars × 16 Steps):** Per-step and per-bar locking (`LOCK BAR` / right-click step lock), single-bar regeneration (`GEN BAR`), and automatic bar/loop mutation (`EVOLVE: OFF / BAR / LOOP`).
* **Smart Dub Rhythms & Scales:** Syncopated off-beat groove engine, Aeolian & Dorian dub scales, MPE expression output, and direct MIDI drag-and-drop export.
* **Flexible Sync:** Seamless DAW host sync (`SYNC: DAW`) or standalone internal clock (`SYNC: INT`, `60–160 BPM`).

#### 8-Channel Dub Mixer, Multi-Out Routing & Master FX
* **8 Independent Channels:** `1 CHRD` (Chords), `2 SUB` (Sub Bass), `3 RAIN` (Atmospheric Rain/Storm), `4 VINYL` (Dust & Crackle), `5 PERC` (Analog Low-Tom Percussion), `6 HATS` (Dub Hi-Hats), `7 DEL` (Stereo Tape Delay), `8 REV` (Dark Dub Reverb).
* **Multi-Out Support:** Route all 8 stems individually into your DAW mixer (VST3/CLAP on Desktop, 18-out VST 2.4 on PowerPC Mac).
* **Visualizers & 12 Skins:** Real-time 8-band modulatable Dub EQ (`60 Hz – 12 kHz`), Dual 3D/2D Wavetable Oscilloscopes, Triple LFO matrix, volumetric smoke haze, and 12 switchable UI themes.

### Installation
* **Linux:** Copy `.vst3` to `~/.vst3/` and `.clap` to `~/.clap/`.
* **Windows 11:** Copy `.vst3` to `C:\Program Files\Common Files\VST3\` and `.clap` to `C:\Program Files\Common Files\CLAP\`.
* **Mac OS X PowerPC:** Copy `Dream Dub Chords Station.vst` to `~/Library/Audio/Plug-Ins/VST/` and rescan plugins in Ableton Live 7.

---

## Русский

### Описание
**Dream Dub Chords Station v11.0** — кроссплатформенный даб-техно синтезатор для создания глубоких, гипнотических аккордовых стэбов в духе классического аналогового оборудования, эволюционирующих полиритмических секвенций и живого даб-сведения. Написан на чистом C++ и работает нативно на **Linux (x86_64)**, **Windows 11 (x64)** и классических компьютерах **Apple Mac OS X PowerPC (G4 / G5)**.

### Основные возможности

#### 5 фирменных звуковых движков (банков вейвтейблов и PM-синтеза)
1. **HEAVENCHORD (Nord G2 `Dub LFOChord Scr`):** 4-голосный стек пил (`+0, +3, +7, +12` полутонов) с треугольным LFO `0.64 Гц` на фазу/ширину импульса и 24 дБ/окт резонансным фильтром.
2. **GIRIU DVASIOS (`Polymer Ship Horn -6 st`):** Глубокий минорный «корабельный горн» со сдвигом строя на `-6.00 st`, взвешенной динамикой голосов (`+48 / +30 / -18 / -13`) и насыщенным фильтром `Rasp 565 Гц`.
3. **BASICNOISE (`Polymer Ship Horn 0 st`):** Вейвтейбл `Ship Horn` в основном строе (`0.00 st`) с саб-осциллятором `-1` октава и резонансом `Rasp 503 Гц`.
4. **DIVE CRAFT (`Polymer Ship Horn + UK780 Punch`):** Пробивной стэб `565 Гц` с усиленным резонансом для глубоких посылов на реверберацию и ленточный дилэй.
5. **SPLNCH TAPE (`Phase-4 Dub Chord`):** 4-операторный синтезатор фазовой модуляции (PM) на пилах с соотношением `2:1` (`-12, 0, +3, +7` полутонов), фазовыми сдвигами (`0°, 0°, -51°, +18°`) и огибающей индекса модуляции.
*(А также банки **Juno-106**, **Raw Hybrid** и режим **Random Drift** со случайной сменой движка на каждом ударе).*

#### Алгоритмический 128-шаговый даб-секвенсор
* **До 128 шагов (8 тактов × 16 шагов):** Блокировка отдельных шагов (правый клик) и целых тактов (`LOCK BAR`), перегенерация выбранного такта (`GEN BAR`) и автоматическая эволюция паттерна (`EVOLVE: OFF / BAR / LOOP`).
* **Синхронизация и грув:** Синкопированные даб-ритмы, лады Aeolian и Dorian, поддержка MPE, перетаскивание MIDI-паттерна мышью в DAW, работа от хоста (`SYNC: DAW`) или встроенного клока (`SYNC: INT`, `60–160 BPM`).

#### 8-канальный даб-микшер, мульти-выходы и визуализация
* **8 независимых каналов:** `1 CHRD` (аккорды), `2 SUB` (саб-бас), `3 RAIN` (дождь/гроза), `4 VINYL` (треск винила), `5 PERC` (аналоговый Low-Tom), `6 HATS` (даб-хэты), `7 DEL` (стерео тейп-дилэй), `8 REV` (тёмный даб-реверб).
* **Мульти-выходы (Multi-Out):** Вывод всех 8 каналов на отдельные дорожки микшера DAW (VST3/CLAP на ПК и 18-канальный VST 2.4 на PowerPC Mac).
* **Визуализация и 12 скинов:** 8-полосный модулируемый эквалайзер (`60 Гц – 12 кГц`), двойной 3D/2D-осциллоскоп, матрица из 3 LFO, атмосферный дым и 12 тем оформления.

---

**sCRAM pROJECT © 2026**
