# Master Automation (VST3 / Standalone)

Multi-FX de automatización rápida para canal Master y buses de melodías en **FL Studio** (Windows x64), construido con **JUCE 8 (C++20 + CMake)** y **WebView2 (React + TypeScript + Vite)** en estilo **Dark Hardware Neumorphism**.

## Módulos y cadena de señal

`Input` → `[1. EQ & Underwater]` → `[2. Halftime]` → `[3. Reverb]` → `[4. Vinyl Spin]` → `[Master Volume]` → `Output`

1. **EQ & Underwater:** Filtro multimodo (`12/24 dB/oct`, presets `808 CUT`, `HIGH-PASS`, `LOW-PASS`, `RADIO`, `CUSTOM`) + LFO triangular sincronizado al BPM.
2. **Halftime:** Buffer circular `0.5x` sincronizado al BPM del DAW con *crossfade* anti-clic (`Smooth`) y `Band Split`.
3. **Reverb:** Modos `ROOM`, `HALL`, `PLATE` y `DARK AMBIENT` con `Pre-Delay`, `Damping` y `Low-Cut`.
4. **Vinyl Spin-Down / Spin-Up:** Frenado y arranque de vinilo calculado matemáticamente al BPM con interpolación Lagrange de 4 puntos.
5. **Master:** Global Bypass (`5 ms` *crossfade*), knob `MASTER` (`-∞ dB` a `0 dB`) y faders `IN/OUT` con medidores de pico a `60 fps`.

---

## Descarga directa del instalador (`.exe`)

Cada *push* a `main` ejecuta [`.github/workflows/build-windows.yml`](.github/workflows/build-windows.yml) en `windows-latest` y publica automáticamente **`MasterAutomation_Setup_v1.0.0.exe`** en la pestaña **Releases** de GitHub.

El instalador incluye un asistente paso a paso que instala:
- `Master Automation.vst3` en `C:\Program Files\Common Files\VST3\`
- Aplicación `Standalone` (opcional)
- Comprobación/instalación automática de *Microsoft Edge WebView2 Runtime* si falta en el sistema.

---

## Compilación manual en Windows

```powershell
.\build_windows.ps1
```

Genera el instalador en `dist_installer\MasterAutomation_Setup_v1.0.0.exe` (requiere Visual Studio 2022 C++, Node.js, CMake e Inno Setup 6).
