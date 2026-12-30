# Corintia

Free firmware for the **Fosi Audio DAP Neo**, built for one thing: getting quickly to what you
want to hear, even with thousands of tracks, and with one hand.

**[Website](https://gaiado.github.io/corintia-dap/en/)** ·
**[Download](https://github.com/gaiado/corintia-dap/releases/latest)** ·
[Español](README.md)

![Corintia screenshots](docs/capturas/todas.png)

> Corintia runs on the device: it boots, reads the card and plays music. It is an independent
> project, not made or endorsed by Fosi Audio; installing it is at your own risk. The Neo's
> recovery mode cannot be overwritten, so you can always go back to the official firmware.

## What it offers

- **Long lists made easy.** A letter index (with a second letter), wheel search that ignores
  accents, lists that wrap around, and a footer that tells you where you are.
- **Now Playing at a glance.** A large cover, a format tag that changes colour with the quality
  of the file (hi-res, lossless, lossy) and the controls right there.
- **Synced lyrics** from an `.lrc` file next to the track; turn them on in the Now Playing
  actions.
- **Sound, explained.** The five filters of the CS43198 DAC described in plain words, a
  seven-band equalizer plus parametric AutoEQ curves from the card (`EQ` folder),
  ReplayGain, gain, balance and a maximum volume. The **Signal** screen gathers what is
  playing and what is done to it, with the real battery voltage.
- **Gestures your way**, with no combination that can leave the player unusable.
- **Quick menu**: hold Power and change the gain, the equalizer, the brightness or Bluetooth
  without leaving the song.
- **Seven languages**: English, Spanish, Portuguese, French, German, Italian and Simplified
  Chinese. Dark and light themes.
- Gapless playback, queue, favourites, items pinned to Home, recents, sleep timer, a rest
  screen with the time, Bluetooth
  headphones and USB sound card mode.

It plays FLAC, ALAC, MP3, AAC, Opus, Ogg Vorbis and WAV. **It does not play DSD or APE**, which
the stock firmware does.

## How to use it

These are the defaults; almost all of it can be changed in Settings → Controls.

| Gesture | What it does |
|---|---|
| Turn the wheel | Moves the cursor; in Now Playing, picks a control |
| OK | Opens or plays; in Now Playing, pauses |
| Hold OK and release | Back |
| Keep holding OK | Actions for the selected item (can be turned off) |
| Power | Screen off |
| Hold Power | Quick menu: gain, equalizer, brightness, Bluetooth, sleep timer and power off |
| Vol + and − | Volume |
| Hold Vol | Next or previous track; or keep changing the volume, your choice |

## Install

No programs and no commands, from Windows, macOS or Linux:

1. Download `DP3_Vnnn.IMG` from the
   [latest release](https://github.com/gaiado/corintia-dap/releases/latest).
2. Connect the Neo to your computer and copy the file to the top level of the small drive,
   **DAP Sys** (40 MB). Not to the microSD card.
3. Eject, unplug, then switch the Neo off and on. It installs by itself and Corintia starts.

Tested on Fosi's official firmware (V162). If the computer doesn't see the Neo, switch it off
and on and plug it in again. On macOS, delete the hidden `._DP3_Vnnn.IMG` the Finder leaves
next to the file, if you can see it. Updating from one Corintia version to the next the same
way (pick "Transfer files" when you plug it in) is supported by the engine but has not been
tested yet.

### Recovery mode (Linux), to rescue a player or as an alternative

The Neo's recovery mode cannot be overwritten, so a firmware can always be written again.
The [installation guide](docs/instalar.md) (in Spanish) has the details.

1. Build the rescue tool once: `tools/rescate.sh` (a patched `rkdeveloptool`).
2. Switch the Neo off with the RST pinhole button. Hold Vol +, Vol − and OK, plug in the USB
   cable and release after two or three seconds. The screen stays black.
3. Write the image to both slots and restart:

```
sudo .toolchain/rkdeveloptool/rkdeveloptool td      # must say Test Device OK.
sudo .toolchain/rkdeveloptool/rkdeveloptool wl 30720 neo_slot.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool wl 0 neo_slot.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool rd
```

## Try it on Linux

```bash
./sim.sh            # demo library (silent)
./sim.sh grande     # 1200 test tracks that do play
./sim.sh ~/Music    # your own music
```

It needs `cmake`, a C compiler and SDL2. In the simulator: arrow keys or the mouse wheel to
turn, Enter for OK, P for Power, + and − for the volume.

## Build the firmware

```
tools/toolchain.sh   # once: puts the ARM compiler in .toolchain/ (Ubuntu/Debian, no sudo)
./firmware.sh        # builds and leaves the image in build/corintia/
```

At the end it prints how much of each memory area of the player is used: the code takes about
152 KB of 157.3 KB. Builds are local; GitHub only publishes the website.

## How it is made

Corintia is an interface on top of the [NeoDial](https://github.com/BasilSkyWalk/NeoDial)
(EchoPod) engine, included as a git submodule from [a fork](https://github.com/gaiado/NeoDial)
with two small changes (144 px covers and the wait of the USB prompt). The engine provides the
sound, the library and access to the hardware; `src/corintia` provides everything you see.

| Part | Files | What for |
|---|---|---|
| Application | `app.c` | Start-up, gesture dispatch, when to redraw |
| Services | `services.c`, `media.c` | The only door to the engine: settings, library, player, covers |
| Store | `store.c` | Its own file on the card: welcome seen, pins, recents and favourite tracks |
| Navigation | `nav.c`, `page.h` | Page stack and overlay sheet; each level remembers its cursor |
| Pages | `page_*.c` | Home, search, library lists, favourites and recents, Now Playing, track info, Settings, equalizer, Bluetooth, date and time, welcome, rest screen |
| Sheets | `sheet*.c` | Actions, letter index, seek, quick menu |
| Controls | `controls.c`, `input.c` | Which gesture does what, as chosen in Settings |
| Components | `list.c`, `chrome.c`, `notice.c` | List, header and footer, notices and volume |
| Drawing | `draw.c`, `theme.c` | Primitives, the measurement system and the dark and light schemes |
| USB | `usb.c` | The prompt shown when plugged into a computer, and the sound card controls |
| Language | `lang.c`, `strings_keys.c` | Texts are written in Spanish in the code and go through `tr()`; each language is a pack inside the image (`assets/lang/`) that `tools/build_strings.py` builds from `assets/strings_<language>.json` |
| Generated | `fonts.c`, `icons.c` | The Inter typeface and the icons, from `tools/build_assets.py` |

Two rules hold the design together:

- **Prepare, then draw.** The screen is drawn in strips of 16 rows, so each page reads from the
  engine once per frame (`prepare`) and draws only from that copy (`draw`).
- **No dynamic memory.** All state is static and of fixed size.

The code comments and the rest of the documentation are in Spanish.

## Translations

The translations have not been reviewed by native speakers. Corrections are welcome: each
language is one file, `assets/strings_<language>.json`.

## License

GPL-3.0-or-later, like the engine it builds on. See [LICENSE](LICENSE).
An independent project, not affiliated with Fosi Audio.
