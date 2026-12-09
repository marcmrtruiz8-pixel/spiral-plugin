# Spiral

Plugin de efecto para Ableton Live (macOS, AU + VST3, universal) que reproduce el Beat FX «Spiral» de las mesas Pioneer DJM: un delay de realimentación alta cuyo pitch se desliza al cambiar el tiempo.

## Instalar

Descarga `Spiral.pkg` de la última [Release](../../releases) y ábrelo. Desinstalar: *Aplicaciones → Spiral → Uninstall Spiral*.

## Cómo se construye

Todo se compila en GitHub Actions (`.github/workflows/build.yml`) en un runner macOS:

1. Test del DSP: el port C++ (`Source/SpiralDSP.h`) se compara muestra a muestra con el DSP del prototipo web (`tests/proto_dsp.js`).
2. Compilación JUCE 8 con CMake, binario universal arm64 + x86_64.
3. Validación con `auval` y `pluginval`.
4. Instalador `Spiral.pkg` (sin firmar) con desinstalador.
5. Al subir una etiqueta `vX.Y.Z`, el `.pkg` se publica en Releases.

## Estructura

- `Source/SpiralDSP.h` — motor de sonido (sin dependencias)
- `Source/PluginProcessor.*` — parámetros, tempo de Ableton, estado
- `Source/PluginEditor.*` — interfaz
- `installer/` — scripts del instalador y del desinstalador
- `tests/` — test de paridad con el prototipo
