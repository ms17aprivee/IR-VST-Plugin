# IRBlend Studio – IR-Loader & Blender (VST3 für Reaper 7)

Ein eigenständiges Impulse-Response-Plugin mit dem Funktionsumfang von Bogren Digital IRDX Studio,
geschrieben in C++ mit JUCE 8. Eigener Name und eigenes Design, keine Bogren-Assets.

![Screenshot](Screenshot.png)

## Funktionen

| Bereich | Funktion |
|---|---|
| **Blend Mixer** | 5 IR-Slots. Grafisches Blend-Pad: der Puck wird zwischen 5 Knoten gezogen, die Gewichte ergeben sich aus dem Abstand. Umschaltbar auf den klassischen Fader-Modus. |
| **Pro Slot** | Level, On/Off, Pan, Polarität (Ø), Phase Shift 0–5 ms (fraktional, zur Phasenausrichtung) |
| **5-Band-EQ pro Slot** | Low Cut, Low Shelf (120 Hz), Mid (Peak, 200 Hz–5 kHz), High Shelf (6 kHz), High Cut |
| **Resonance pro Slot** | Resonanz-Peak mit hoher Güte (40–300 Hz, ±12 dB), für den „Thump“ des Cabinets |
| **IR Library** | Ordner-Scan (rekursiv), Suche mit mehreren Wörtern, Favoriten (★), „Zuletzt“, Duplikate ausblenden (MD5) |
| **Preview** | Wenn du ein IR in der Liste anklickst, erscheint sein Frequenzgang gestrichelt, ohne dass es geladen wird |
| **Audition-Modus** | Das gewählte Library-IR läuft solo, der Blend bleibt dabei unverändert. Mit ↑/↓ oder ‹ › schnell durchschalten. |
| **Export** | Der aktuelle Blend wird als ein einzelnes WAV gespeichert (mono, 24 Bit, auf −1 dBFS normalisiert), mit Presets für Helix, Quad Cortex, Axe-Fx III/FM9 und generische Formate |
| **Dynamic Speaker** | Pegelabhängige Lautsprecher-Emulation: Bass-Resonanz komprimiert und wandert, Höhen verdichten sich, sanfte Auslenkungs-Sättigung |
| **Global** | Input, Output, Mix (Dry/Wet), IR-Länge (20–1000 ms) |
| **Projekt** | Alle Parameter sind automatisierbar. Die IR-Daten werden ins Reaper-Projekt eingebettet, das Projekt läuft also auch ohne die Originaldateien. |

**Hinweis zu „Dynamic Speaker“:** Die IRDX-Technologie von Bogren ist proprietär und basiert auf Machine Learning.
Hier steckt eine eigene, vereinfachte DSP-Annäherung dahinter und keine Nachbildung davon.
**Export-Presets:** Samplerate und Länge sind gängige Werte. Bitte gegen das Handbuch deines Geräts prüfen.

## Bauen unter Windows 10/11

1. Installieren:
   - **Visual Studio 2022 Community** mit dem Workload *„Desktopentwicklung mit C++“*
   - **CMake** (https://cmake.org/download, bei der Installation „Add to PATH“ wählen)
   - **Git** (https://git-scm.com)
2. Doppelklick auf **`build_windows.bat`**. Am besten per Rechtsklick → *Als Administrator ausführen*, dann wird das Plugin direkt installiert.
   Beim ersten Mal lädt CMake JUCE automatisch herunter. Das dauert ein paar Minuten.
3. Das fertige Plugin liegt unter `build\IRBlendStudio_artefacts\Release\VST3\IRBlend Studio.vst3`
   und wird nach `C:\Program Files\Common Files\VST3` kopiert.
4. In Reaper: *Options → Preferences → Plug-ins → VST → Re-scan*. Danach erscheint **„IRBlend Studio“** unter *VST3: IRBlend Studio (Mark Audio)*.

**Ohne eigenen Compiler:** Lade den Ordner in ein GitHub-Repository hoch. Die enthaltene Action
(`.github/workflows/build.yml`) baut die Windows-VST3 automatisch, du lädst sie dann unter *Actions → Artifacts* herunter.

Manuell:
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target IRBlendStudio_VST3
```

## Tipps für Reaper

- Setze das Plugin hinter eine Amp-Simulation ohne Cab. Bei Mono-Gitarrenspuren ist die Ausgabe stereo, sobald du Pan nutzt.
- Damit die Suchbox Tastatureingaben bekommt, mach im FX-Fenster einen Rechtsklick auf den Plugin-Titel und aktiviere *„Send all keyboard input to plug-in“*.
- Die Latenz ist null, weil die Faltung mit uniformer Partitionierung und direktem Kopf arbeitet.

## Projektstruktur

```
Source/IRDsp.h            Biquads, IR-Rendering (EQ/Resonanz/Phase), Resampling, Dynamic Speaker
Source/PluginProcessor.*  Parameter, 5 Slots, Blend-Gewichte, Faltung, Export, State
Source/IRLibrary.*        Scan, Suche, Favoriten, Recents, Duplikate
Source/PluginEditor.*     Oberfläche (LookAndFeel, Blend-Pad, Frequenzgang, Slots, Library)
Tests/OfflineTest.cpp     Optionaler Test (-DIRB_TESTS=ON)
```

**Funktionsweise:** Bei jeder Parameteränderung werden die 5 Slots offline zu *einem* Stereo-IR verrechnet
(EQ und Resonanz werden aufs IR selbst angewendet). Im Audio-Thread läuft also nur eine einzige Faltung, und JUCE blendet weich zum neuen IR über.
Der Export nutzt dieselbe Render-Funktion.
