# PETSynth

Polyphonic subtractive synthesizer for Windows, available as a VST3 plugin and a standalone app. Built with C++17 and JUCE 8.

[![Build](https://github.com/GeovaneCFilho/PETSynth/actions/workflows/build.yml/badge.svg)](https://github.com/GeovaneCFilho/PETSynth/actions/workflows/build.yml)

![PETSynth interface](docs/images/petsynth-ui.png)

## Features

- Four waveforms: sine, sawtooth, square and white noise
- Mono mode with portamento, or poly mode with up to 8 voices
- ADSR amplitude envelope per voice
- Low-pass and high-pass filters, 6 dB/octave each, from 20 Hz to 20 kHz
- Parameters exposed to the host for automation and saved with the session

Tested in FL Studio on Windows.

## Architecture

```
MIDI in ──> voices (oscillator × ADSR) ──> sum ──> gain ──> low-pass ──> high-pass ──> stereo out
```

| Component | File | Responsibility |
|---|---|---|
| `PETSynthAudioProcessor` | `src/PluginProcessor` | MIDI handling, voice allocation, synthesis, filters and saved state |
| `PETSynthAudioProcessorEditor` | `src/PluginEditor` | Fixed 1200 × 600 interface and its links to the parameters |
| `FigmaKnob`, `FigmaLever` | `src/PluginEditor` | Custom rotary controls drawn from the exported design assets |

**Parameters.** All of them live in a JUCE `AudioProcessorValueTreeState`, which connects the interface, host automation and saved state. The audio thread reads each value once per block.

**Envelope.** Each voice runs its own state machine (idle, attack, decay, sustain, release) with exponential segments.

**Filters.** Both are one-pole filters in series. The high-pass is the input minus its own low-passed copy.

**Cutoff scale.** The marks on the panel are not evenly spaced in frequency, so the parameter uses a piecewise logarithmic range with the same marks. The lever always points at the actual cutoff.

**Controls.** Knob bodies and shadows stay still while only the pointer turns, so the light direction never changes. Levers rotate around their base and recompute their shadow at every angle.

## Parameters

| ID | Range | Default |
|---|---|---|
| `waveform` | Sine, Square, Sawtooth, White Noise | Sine |
| `polyMode` | Monophonic, Polyphonic | Monophonic |
| `attack`, `decay`, `release` | 0.001 to 5 s | 0.01, 0.1, 0.3 s |
| `sustain` | 0 to 1 | 0.7 |
| `lpfCutoff` | 20 Hz to 20 kHz | 20 kHz |
| `hpfCutoff` | 20 Hz to 20 kHz | 20 Hz |
| `portaOn` | Off, On | Off |
| `portaTime` | 0 to 2 s | 0.1 s |
| `gain` | −60 dB (silent) to 0 dB | −20 dB |

## Build

Requirements:

- Windows with Visual Studio 2022 or later and the *Desktop development with C++* workload
- CMake 3.22 or later (4.2 or later for Visual Studio 2026)
- Git

```powershell
git clone https://github.com/GeovaneCFilho/PETSynth.git
cd PETSynth
cmake -S . -B build
cmake --build build --config Release --parallel
```

The first configuration downloads JUCE 8.0.12, the only dependency.

| Output | Path |
|---|---|
| VST3 | `build/PETSynth_artefacts/Release/VST3/PETSynth.vst3` |
| Standalone | `build/PETSynth_artefacts/Release/Standalone/PETSynth.exe` |

To use the plugin in a DAW, copy `PETSynth.vst3` to `C:\Program Files\Common Files\VST3` and rescan plugins.

## Project structure

```
PETSynth/
├── .github/workflows/build.yml   Windows build on every push
├── assets/ui/                    Interface images compiled into the plugin
├── docs/images/                  Images used in this README
├── src/
│   ├── PluginProcessor.h/.cpp    Audio engine and parameters
│   └── PluginEditor.h/.cpp       Interface and custom controls
├── CMakeLists.txt
└── LICENSE
```

## Known limitations

- Sawtooth and square are not band-limited, so high notes produce audible aliasing.
- Velocity is ignored: every note plays at the same level.
- A ninth simultaneous note is dropped, since there is no voice stealing.
- MIDI events are applied at the start of each audio block, not at their exact sample.
- Switching from poly to mono while holding notes can leave a note hanging.
- Eight voices at 0 dB gain exceed full scale.
- The host also lists a `freq` parameter that has no effect on the sound.

## Credits

Concept, interface design and technical direction by [Geovane Caetano Filho](https://github.com/GeovaneCFilho), at PET EEL, Federal University of Santa Catarina (UFSC). The C++ code was generated with AI tools under his direction.

## License

[AGPL-3.0](LICENSE). JUCE is used under the same license.
