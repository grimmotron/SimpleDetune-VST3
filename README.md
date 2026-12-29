# Simple Detune

A tiny VST3 pitch-shift effect with a single stepped knob: **-24 to +24 semitones**, default 0.
Designed with guitar and bass in mind (down-tuning simulator, capo-free detunes), but it works on
any instrument or track.

<p align="center">
  <img src="resource/SimpleDetune02.png" alt="Simple Detune - single stepped detune knob" width="240">
</p>

## Features

- One knob, 49 detented positions, one semitone per step (displayed as `-12 st`, `+7 st`, ...)
- Turn the knob or scroll the mouse wheel; the graphic read-out follows every step
- Double-click the knob to reset to 0
- Clean click-free parameter changes (smoothed dry/wet crossfade)
- Constant, host-reported latency — pitch stays stable, including at the 0 position
- Mono or stereo in/out, works on any sample rate
- Small CPU footprint: one delay line and two interpolated read taps
- Sharp on high-DPI screens: all graphics ship with 2x versions
- No splash screen, no iLok, no license fees. MIT-licensed code.

## How the sound is made

The DSP is a classic two-tap "delay-line / Doppler" pitch shifter: two read heads sweep through a
short delay line half a cycle apart, crossfaded with Hann windows so the sum of gains is always 1.
The delay window is 50 ms, which keeps the effect solid on low bass strings at the cost of 25 ms
of latency (reported to the host). At 0 semitones the output is a pure half-window delay with the
shifted path faded out, so latency is identical whether the knob is at 0 or at ±24.

Tweak `kWindowMs` in `source/processor.h` to trade low-frequency quality against latency.

## Build (Windows)

You need [Visual Studio 2022](https://visualstudio.microsoft.com/) (free Community edition — tick
"Desktop development with C++"), [Git for Windows](https://git-scm.com/), and the
[Steinberg VST3 SDK](https://github.com/steinbergmedia/vst3sdk) cloned **with submodules** (the
GitHub zip download is incomplete):

```bat
git clone --recursive https://github.com/steinbergmedia/vst3sdk.git C:\SDKs\vst3sdk
```

Then, from this folder in an "x64 Native Tools Command Prompt for VS 2022" (or just double-click
`COMPILE.bat` if the SDK is at `C:\SDKs\vst3sdk`):

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -Dvst3sdk_SOURCE_DIR=C:/SDKs/vst3sdk
cmake --build build --config Release
```

The plug-in ends up in `build\VST3\Release\SimpleDetune.vst3`. Copy the **whole folder** (it is a
bundle, not a single file) to `C:\Program Files\Common Files\VST3\` and rescan plug-ins in your DAW.

## Graphics

Everything visual lives in `resource/` and is rendered with Blender. Every image has a 1x and a 2x
(high-DPI) version; VSTGUI picks the matching one automatically:

| File | What it is |
|---|---|
| `background.png` / `background_2x.png` | 240 x 280 px (480 x 560 for 2x) window background |
| `knob.png` / `knob_2x.png` | filmstrips: 49 knob images (120 x 120 px, 240 x 240 for 2x) stacked vertically (frame 0 = -24, frame 24 = 0, frame 48 = +24) |
| `value.png` / `value_2x.png` | filmstrip: 49 read-out images (28 x 28 px, 56 x 56 for 2x) laid out **horizontally in one row** (unlike the vertical knob strip), same frame order (frame 0 = -24, frame 48 = +24) |
| `detune.uidesc` | VSTGUI XML layout: knob and read-out positions, window size, 1x/2x bitmap pairing |
| `SimpleDetune02.png` | screenshot used above (repo only, not part of the plug-in) |

To re-render the knob: render 49 frames turning from -135° to +135° on a transparent background,
stack them vertically
(`magick montage frame_*.png -tile 1x49 -geometry +0+0 -background none knob.png`), once at
120 x 120 and once at 240 x 240. If you change the frame size, update `multiframe-size` and the
knob `size` in `detune.uidesc`.

## Project layout

```
source/processor.*    the audio processor (pitch-shift DSP)
source/controller.*   parameter definition, GUI creation, state save/load
source/entry.cpp      VST3 factory registration
resource/             graphics + VSTGUI layout
```

## License

MIT. "VST" is a trademark of Steinberg Media Technologies GmbH.