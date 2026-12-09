# Spiral

An effect plugin for Ableton Live (macOS, AU + VST3, universal Apple Silicon / Intel) that recreates the "Spiral" Beat FX found on DJ mixers: a high-feedback delay whose pitch glides as the time changes.

## Install

1. Download `Spiral.pkg` from the latest [Release](../../releases/latest) and open it.
2. Because it isn't signed, macOS blocks it the first time: *System Settings → Privacy & Security → Open Anyway*.
3. In Ableton: *Plug-Ins → Audio Units → Spiral → Spiral* (or VST3). If it doesn't show up: *Settings → Plug-Ins → Rescan*.

Uninstall: *Applications → Spiral → Uninstall Spiral*.

## How to use it

- **ON / OFF**: the effect kicks in instantly. When you turn it off, the tail keeps ringing (release).
- **X-Pad**: with the effect off, touching it turns the effect on while you hold, and letting go triggers the release. With the effect on, it only changes the time. Pressing ON/OFF while you hold keeps it on.
  - *Snap: beats* jumps from value to value; *Snap: free* glides continuously.
  - *Equal* uses evenly sized steps; *Smooth* places each value at its true distance (the same gesture gives the same pitch change).
- **Beat ◀ ▶**: RES (10 ms), 1/16 … 8 beats, always following Ableton's BPM.
- **Time**: turning it switches to manual mode (10 ms to 8 s).
- **Level/Depth**: mix and amount of feedback.
- **Low / Mid / Hi**: the bands that go into the effect.
- **Freeze**: freezes the loop.
- **Fine tuning**:
  - *Pitch speed*: how smooth the glissando is.
  - *Tail*: length of the tail.
  - *Diffusion*: from crisp echoes to a reverb-like cloud.
  - *Colour*: filter inside the loop.
  - *Width*: stereo spread.
  - *Volume*: output volume.
- **Exact values**: click the value box of any knob, type the value and press Enter. Double-click a knob to reset it to its default. Shift + drag for finer control.
- **Presets**: menu in the top bar (◀ ▶, Save, Save as, Rename, Delete). Your presets are saved in `~/Library/Audio/Presets/Spiral`.
- **Interface**: a plain black-and-white sketch look (square edges, simple controls) so the visual design is still open; only the Vortex screen keeps its LED look. The menu in the top-right corner picks the layout (A Classic, B X-Pad on top, C Screen in the centre) and the size (75–200 %).
- **Rearranging the interface**: with the padlock open you can move blocks and resize them; *Reset layout* restores the factory layout.
- **MIDI**: every parameter can be mapped with Cmd+M in Ableton, including *X-Pad position* and *X-Pad touch*.

## How it's built

Everything is built on GitHub Actions (`.github/workflows/build.yml`) on a macOS runner:

1. Tests:
   - the C++ engine (`Source/SpiralDSP.h`) is compared sample by sample with the web prototype's DSP (`tests/proto_dsp.js`);
   - the X-Pad is compared with the prototype's formulas;
   - the CPU test checks that the engine stays under 5 % of one core.
2. Build with JUCE 8 and CMake: universal arm64 + x86_64 binary.
3. Validation with `auval` and `pluginval` (level 10).
4. `Spiral.pkg` installer (unsigned) with an uninstaller.
5. When `VERSION` changes, the `.pkg` is published as a Release.

## Structure

- `Source/SpiralDSP.h`: sound engine (no dependencies).
- `Source/XPad.h`: X-Pad maths and rules.
- `Source/Presets.*`: factory and user presets.
- `Source/PluginProcessor.*`: parameters, Ableton tempo and state.
- `Source/PluginEditor.*`, `Source/UI/*`: interface (modules, sketch look, Vortex).
- `Resources/fonts`: Michroma (used by the Vortex screen) and Manrope (SIL Open Font License).
- `installer/`: installer and uninstaller.
- `tests/`: parity, X-Pad and CPU tests.
