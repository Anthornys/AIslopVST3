# Leviathan X — Gojira-Tarzı Metal Gitar VST3 Eklentisi (JUCE 8 / C++17)

Neural DSP Archetype: Gojira esintili, modern high-gain metal tonları için tasarlanmış açık kaynaklı bir **VST3 / Standalone / AU** eklenti projesidir.

## Sinyal Zinciri ve Özellikler

- **Noise Gate**: Hızlı attack/release ve 4 dB hysteresis ile palm-mute ritimleri sıkılaştırır.
- **Pitch / Whammy (WOW) Pedalı**: Çift pencereli (dual-grain Hann) pitch shifter (`-24` ila `+24` yarım ton + Mix).
- **Overdrive Boost Pedalı**: 260 Hz HPF + 780 Hz mid push + asimetrik soft diode clipping ile amfiyi sıkılaştırır.
- **3 Kanallı High-Gain Amfi**: `Clean`, `Crunch` ve **5150-tarzı `Lead`** kanalları, **4x internal oversampling** (düşük aliasing, temiz yüksek frekans) ve Bass / Mid / Treble / Presence / Depth / Master kontrolleri.
- **Dahili 4x12 Kabin Simülatörü**: Celestion V30 karakterinde, SM57–Ribbon mikrofon dengesi ve Low/High Cut filtreleri (kendi IR'ınızı DAW'da yüklemek için bypass edilebilir).
- **9-Bant Grafik EQ**: `63 Hz` – `16 kHz` arası `±12 dB`.
- **Stereo Post-FX**: Stereo Chorus, Ping-Pong Delay ve Hall Reverb.
- **5 Fabrika Preseti**:
  1. `Gojira Rhythm (Tight)`
  2. `Silvera Pitch Lead`
  3. `Flying Whales Ambient`
  4. `Magma Crunch`
  5. `Stranded Brutal`

## Derleme (Build) — Windows / macOS / Linux

Bu proje `CMake` ile otomatik olarak **JUCE 8.0.4** kütüphanesini indirip `.vst3` ve Standalone uygulamayı derler.

### Gereksinimler
- **Windows**: Visual Studio 2022 (`Desktop development with C++`) + CMake 3.22+
- **macOS**: Xcode Command Line Tools + CMake 3.22+
- **Linux**: `g++` / `clang++`, CMake 3.22+ ve JUCE sistem paketleri (`libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev libxrandr-dev libxcursor-dev`)

### Tek Komutla Derleme

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Derleme bittikten sonra `COPY_PLUGIN_AFTER_BUILD TRUE` ayarı sayesinde `.vst3` dosyası otomatik olarak sistem VST3 klasörünüze kopyalanır:
- **Windows**: `C:\Program Files\Common Files\VST3\Leviathan X.vst3`
- **macOS**: `~/Library/Audio/Plug-Ins/VST3/Leviathan X.vst3`
- **Linux**: `~/.vst3/Leviathan X.vst3`

## Sadece DSP Motorunu Test Etmek (JUCE Gerektirmez)

```bash
g++ -std=c++17 -O2 -Wall -Wextra test_dsp.cpp -o test_dsp && ./test_dsp
```
