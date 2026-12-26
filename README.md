# thisismade CSS 2000 · Channel Strip für Debian/Ubuntu und macOS

Filter, Kompressor und 4-Band-Equalizer in einem Plugin, im thisismade-Design mit Knopffarben nach SSL-Vorbild.

![thisismade CSS 2000](data/thisismade-CSS-2000.png)

## Installieren

Dateien unter [**Releases**](../../releases/latest).

### macOS (Apple Silicon und Intel)
1. `thisismade-CSS-2000-*-macOS.dmg` herunterladen, öffnen und den Installer darin starten, oder direkt `thisismade-CSS-2000-*-macOS.pkg` laden. Beide installieren dasselbe (VST3, Audio Unit, CLAP).
2. Der Installer ist nicht von Apple notarisiert. Blockiert macOS ihn: **Systemeinstellungen → Datenschutz & Sicherheit → „Dennoch öffnen“**.
3. In der DAW die Plug-ins neu scannen.

### Debian 12, Ubuntu 22.04 oder neuer
```bash
sudo apt install ./thisismade-css-2000_*_amd64.deb
```
Installiert VST3 und CLAP nach `/usr/lib/vst3` und `/usr/lib/clap`. Danach in der DAW die Plug-ins neu scannen. Entfernen: `sudo apt remove thisismade-css-2000`.

Ohne Installer: eines der `linux-x86_64`-ZIPs entpacken und nach `~/.vst3/` bzw. `~/.clap/` kopieren.

## Bedienung

| Bereich | Regler |
|---|---|
| **01 Input / Filter** | INPUT ±20 dB · HIGH PASS bis 350 Hz und LOW PASS ab 3 kHz, je 12 dB/Okt., Endanschlag = aus · phase · filter in |
| **02 Compressor** | THRESHOLD −40…0 dBFS (Spitzenwert) · RATIO 1.5, 2, 4, 6, 10, 20 · RELEASE 50 ms–1,2 s oder auto · MAKE-UP 0–16 dB · comp in · fast attack (1 statt 10 ms) · auto gain (gleicht die mittlere Absenkung aus) |
| **03 Meter / Output** | Pegel IN und OUT (L/R, Spitzenwert, −60…0 dBFS, Clip-Lampe; Klick löscht) · Zeiger für die Absenkung · OUTPUT ±20 dB · soft clip |
| **04 Equalizer** | LF 30–450 Hz und HF 1,5–16 kHz (Kuhschwanz oder bell) · LMF 0,2–2,5 kHz und HMF 0,6–7 kHz mit Q 0,5–3 · alle ±15 dB · eq in |
| **05 EQ Curve** | Frequenzgang von Filtern und EQ, nur Anzeige |
| **Kopfzeile** | eq pre (EQ vor dem Kompressor) · bypass · Presets |

Ziehen nach oben/unten ändert einen Regler, Umschalt = fein, Mausrad, Doppelklick = Grundstellung. Das Fenster lässt sich an der Ecke rechts unten vergrößern.

Signalweg: Input → Phase → Filter → Kompressor → EQ (oder EQ → Kompressor) → Output → Soft Clip, mit 2x Oversampling (Latenz 4 Samples).

## Presets (124)

Default · VOCAL (17) · DRUMS (19) · BASS (11) · GUITAR (13) · KEYS (11) · BUS (11) · MASTER (6) · INSTR (10) · FX (5) · STRIP (16, mit eq pre, auto release und soft clip) · UTIL (4)

Eigene Einstellungen auf Grundlage des CSEQ-G, keine Kopien der Werkspresets anderer Hersteller. Erzeugt mit `tools/gen_presets.py`.

## Tests

- `tests/dsp_test.cpp`: 60 Messungen am Klangteil (Filter, EQ, Ratio, Attack, Release, Soft Clip, fehlerhafte Eingangswerte)
- `tests/plugin_test.cpp`: alle Presets, Bypass, Speichern/Laden, Vorschaubild
- GitHub Actions: pluginval und clap-validator (Linux), auval und pluginval (macOS), Installation unter Debian 12, Debian 13, Ubuntu 24.04 und macOS

## Selbst bauen

```bash
sudo apt install build-essential cmake git libasound2-dev libx11-dev libxinerama-dev libxext-dev \
  libxrandr-dev libxcursor-dev libxcomposite-dev libxrender-dev libfreetype6-dev libfontconfig1-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Css2000_VST3 Css2000_CLAP --parallel
packaging/build-deb.sh "build/Css2000_artefacts/Release/VST3/thisismade CSS 2000.vst3" 1.0.0
```

macOS: zusätzlich das Ziel `Css2000_AU` bauen, dann `packaging/build-macos.sh 1.0.0`.
Neues Release: Version in `CMakeLists.txt` erhöhen und auf `main` pushen.

## Lizenz

Quelltext: BSD 3-Clause (siehe [LICENSE](LICENSE)). Das Plugin nutzt [JUCE](https://juce.com) (AGPLv3 oder JUCE-Lizenz), [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) (MIT) und die Schrift Inter (SIL Open Font License).

Unabhängiges Produkt, nicht mit Solid State Logic verbunden. „SSL“ beschreibt nur das Vorbild der Knopffarben.
