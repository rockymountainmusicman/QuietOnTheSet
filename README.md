# Quiet On The Set

Spectral noise suppression: hiss, hum, room tone, fans, air conditioning, amp noise, tape hiss. Teach it the noise with
**Learn**, or let it find the noise floor by itself (**Adaptive**). An Umberfield plugin, built as a VST3 and a standalone app with
JUCE 8. Stereo or mono. An independent design, not affiliated with or modelled on any other product.

## Quick start
1. Find a few seconds where only the noise plays (before the take starts, a pause in the dialogue).
2. Press **LEARN**, play that part, press **LEARN** again (it shows *Noise print stored*).
3. Play the material and set **Reduction** to taste. Turn **Listen to noise** on for a moment: you should hear only noise. If you
   hear the voice or instrument in it, lower **Sensitivity** (or Reduction).

No time to learn? Choose **Adaptive** (or keep **Print + adaptive**, the default): it follows the quietest level in each
frequency band and keeps up with noise that changes.

## Controls
| Control | What it does |
|---|---|
| LEARN / Clear print | Learn a noise print from what is playing; clear it. The print is saved with the session, in Workshop rigs and in your presets |
| Noise source | *Noise print* (what you learned), *Adaptive* (found automatically), *Print + adaptive* (the louder of the two, the default). Without a print, Noise print works as Adaptive |
| Reduction | How far the noise is turned down, 0 to 60 dB |
| Sensitivity | The threshold above the noise, -12 to +24 dB. Higher treats more as noise (cleaner, but the quiet parts of the source can suffer) |
| Release | How fast a frequency closes after a sound stops, 10 to 1000 ms. Longer keeps tails and reverb, shorter is tighter |
| Smoothing | Keeps the watery, twittering artefacts of noise reduction away. Lower reacts faster |
| Low / High | Only frequencies between them are processed (20 Hz and 20 kHz mean no limit). Drag the band edges on the spectrum too. For example Low 3 kHz for hiss only, High 400 Hz for hum and rumble only |
| Mix | Blend with the dry signal (kept in time) |
| Output | Output level, -24 to +24 dB |
| Stereo link | Both sides get the same reduction, so the image does not move (on by default) |
| Listen to noise | Plays only what is removed |

The spectrum shows the input (grey), the output (teal), the noise level (orange) and the threshold (dashed). The number at the
top right is the average reduction across the band right now.

## Latency
One analysis frame: 2048 samples at 44.1 / 48 kHz (about 43 ms), 4096 at 88.2 / 96 kHz, 8192 above, so the sound is the same at
every rate. It is reported to the host (and to The Workshop and the Modular DAW), which lines everything up. It does not change
while you play.

## Presets
The bar at the top of the window lists the factory presets and **Your presets**. **<** and **>** step through them. **Save** asks for
a name and stores all the current settings, including the noise print, in `Documents / Umberfield Presets / Quiet On The Set` (a small
`.ufxpreset` file, safe to copy to another computer); **Delete** moves one of your presets to the trash, and **Open the presets
folder** shows them. A factory preset changes the settings but keeps your noise print. The same presets appear in the Quiet On The
Set built into The Workshop.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The VST3 and the standalone app end up in `build/QuietOnTheSet_artefacts/Release`. On every push, GitHub Actions builds Windows,
macOS and Linux, runs the DSP test and makes the Windows installer (`QuietOnTheSet-Setup.exe`, under the run's artifacts).
The installer always installs the VST3, optionally the standalone app, and can put a shortcut on the desktop.

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **QuietOnTheSet-Windows** (from *Build*): run `QuietOnTheSet-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`, the app to
  `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **QuietOnTheSet-Mac** (from *Build Mac*): open `QuietOnTheSet-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand), and the app in *Applications / Umberfield Audio* with a Desktop shortcut if you want one. It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **QuietOnTheSet-Linux** (from *Build*): unpack `QuietOnTheSet-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`, the app to
  the applications menu, with a Desktop shortcut if you want one.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor in front and a Fetzer Valve JFET stage behind, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
