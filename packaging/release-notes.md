**thisismade CSS 2000** – Channel Strip mit Filtern, Kompressor, 4-Band-EQ und 124 Presets für Debian/Ubuntu (VST3, CLAP) und macOS (VST3, Audio Unit, CLAP).

![thisismade CSS 2000](https://raw.githubusercontent.com/zc7ryr6ms4-eng/thisismade-CSS-2000/main/data/thisismade-CSS-2000.png)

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
