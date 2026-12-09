# Spiral

Plugin de efecto para Ableton Live (macOS, AU + VST3, universal Apple Silicon / Intel) que reproduce el Beat FX «Spiral» de las mesas DJ: un delay de realimentación alta cuyo pitch se desliza al cambiar el tiempo.

## Instalar

1. Descarga `Spiral.pkg` de la última [Release](../../releases/latest) y ábrelo.
2. Como no está firmado, la primera vez macOS lo bloquea: *Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente*.
3. En Ableton: *Plug-Ins → Audio Units → Marc → Spiral* (o VST3). Si no aparece: *Ajustes → Plug-Ins → Reescanear*.

Desinstalar: *Aplicaciones → Spiral → Uninstall Spiral*.

## Cómo se usa

- **ON / OFF**: el efecto entra al instante. Al apagarlo, la cola sigue sonando (release).
- **X-Pad**: con el efecto apagado, tocar lo enciende mientras mantienes y soltar hace el release. Con el efecto encendido, solo cambia el tiempo. Pulsar ON/OFF mientras mantienes lo deja encendido.
  - *Snap: beats* salta de valor en valor; *Snap: free* desliza en continuo.
  - *Equal* usa casillas iguales; *Smooth* pone cada valor a su distancia real (el mismo gesto da el mismo cambio de pitch).
- **Beat ◀ ▶**: RES (10 ms), 1/16 … 8 beats, siempre con el BPM de Ableton.
- **Time**: al girarlo pasa a modo manual (10 ms a 8 s).
- **Level/Depth**: mezcla y cantidad de realimentación.
- **Low / Mid / Hi**: bandas que entran en el efecto.
- **Freeze**: congela el bucle.
- **Ajustes finos**:
  - *Pitch speed*: suavidad del glissando.
  - *Tail*: largo de la cola.
  - *Diffusion*: de ecos nítidos a una nube tipo reverb.
  - *Colour*: filtro dentro del bucle.
  - *Width*: separación estéreo.
  - *Volume*: volumen de salida.
- **Valores exactos**: haz clic en la casilla de cualquier mando, escribe el valor y pulsa Intro. Doble clic en un mando lo devuelve a su valor por defecto. Shift + arrastrar ajusta más fino.
- **Presets**: menú de la barra superior (◀ ▶, Save, Save as, Rename, Delete). Tus presets se guardan en `~/Library/Audio/Presets/Spiral`.
- **Interfaz**: el menú de la esquina superior derecha elige la disposición (A Classic, B X-Pad arriba, C Pantalla centro), el tema (Booth, Daylight, Midnight) y el tamaño (75–200 %).
- **Mover la interfaz**: con el candado abierto se mueven los bloques y se cambia su tamaño; *Reset layout* vuelve a la disposición de fábrica.
- **MIDI**: todos los parámetros se pueden mapear con Cmd+M en Ableton, incluidos *X-Pad position* y *X-Pad touch*.

## Cómo se construye

Todo se compila en GitHub Actions (`.github/workflows/build.yml`) en un runner macOS:

1. Tests:
   - el motor C++ (`Source/SpiralDSP.h`) se compara muestra a muestra con el DSP del prototipo web (`tests/proto_dsp.js`);
   - el X-Pad se compara con las fórmulas del prototipo;
   - el test de CPU comprueba que el motor no pasa del 5 % de un núcleo.
2. Compilación con JUCE 8 y CMake: binario universal arm64 + x86_64.
3. Validación con `auval` y `pluginval` (nivel 10).
4. Instalador `Spiral.pkg` (sin firmar) con desinstalador.
5. Cuando cambia `VERSION`, el `.pkg` se publica como Release.

## Estructura

- `Source/SpiralDSP.h`: motor de sonido (sin dependencias).
- `Source/XPad.h`: matemáticas y reglas del X-Pad.
- `Source/Presets.*`: presets de fábrica y de usuario.
- `Source/PluginProcessor.*`: parámetros, tempo de Ableton y estado.
- `Source/PluginEditor.*`, `Source/UI/*`: interfaz (módulos, temas, Vortex).
- `Resources/fonts`: Michroma y Manrope (SIL Open Font License).
- `installer/`: instalador y desinstalador.
- `tests/`: tests de paridad, X-Pad y CPU.
