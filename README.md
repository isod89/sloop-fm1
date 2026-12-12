# FM-1 groovebox with wavetables and a chord harp

Firmware for the M-VAVE FM-1: [SLOOP](https://github.com/isod89/sloop-fm1) 2.8.5 plus two additions.

* **WAVE**, a wavetable synth engine based on the oscillator in [Vital](https://github.com/mtytel/vital).
* **OMNI**, a keyboard mode with chord buttons and a strum plate, after
  [FoMni](https://github.com/charlesvestal/fm1-fomni).

SLOOP's four tracks (three synths, one drum machine), pattern recording, song mode and drum kits are unchanged.
Its manual is [README-SLOOP.md](README-SLOOP.md) and [SLOOP.md](SLOOP.md).

> **Untested on hardware.** It passes host tests, but has not run on an FM-1. Back up your projects (web editor)
> and have M-VAVE's official updater ready before installing. Install at your own risk.

## Build the .fwsc on GitHub

1. Fork any of `sloop-fm1`, `fm1-fomni` or `vital` on GitHub (SLOOP is the smallest sensible choice), and clone it.
2. Unzip this folder somewhere else, then run `python3 tools/apply_to_fork.py PATH/TO/YOUR/CLONE` from it.
3. Push the branch with the command it prints.
4. On GitHub open **Actions** in your fork and enable workflows (forks have them off). Open **Build FM-1 firmware**
   in the list; if no run started, push any commit (the **Run workflow** button only shows once the branch is
   your fork's default).
5. Download the **fm1-firmware** artifact. It holds `fm1-sloop-wave-omni.fwsc`.

A tag such as `v0.1` also makes a pre-release. The build downloads JieLi's compiler and SDK from JieLi's server
and Gitee; if either is unreachable, run it again later.

## Install

```
pip3 install mido python-rtmidi
python3 tools/fm1_install.py fm1-sloop-wave-omni.fwsc
```

Or serve the artifact's `installer-site` folder (`python3 -m http.server 8000 --directory installer-site`) and open
`http://localhost:8000/webapp/installer/` in Chrome or Edge.

## The HOME button: a screen for the sound you are playing

Press **HOME** to get the TRACKS screen. Press **HOME** again and, if the selected track is an OMNI track or a WAVE
sound, you get a screen for it; **SELECT** steps through its pages; **HOME** once more is the visualiser, and once
more the TRACKS screen. On any other track HOME goes straight to the visualiser, as in SLOOP.

* **OMNI chord map** (after FoMni's home screen): the chord, its notes, the 16 strings, and the 11 chord buttons
  named as the black keys play them (`-` under a name is minor, `7` a 7th). The sounding chord is filled and the strings
  you play light up. Hold ENV or LFO and the names change. KNOB 1 is the strings' track, 2 the strum, 3 the
  transposition, 4 the arp for the chords.
* **WAVE screen**: the waveform being played, drawn with the warp, and where the morph is in the table. Row **A**
  (KNOB 1 to 4): TABLE, MORPH, WARP, AMOUNT. Press **SELECT** for row **B**: DETUNE, CUTOFF, RESO, ENV>AMT.

If the OMNI track's own sound is WAVE, SELECT goes chord map, WAVE row A, row B and round.

## OMNI mode

Select the track whose sound the **chords** should use (turn ALGORITHM). Hold **SEL** and turn **KNOB 1** (CHORD)
to `OMNI>1`, `OMNI>2` or `OMNI>3`: the number is the track whose sound the **strings** use.

A good start: track 2 with the preset `OMNI ORGAN` set to `OMNI>1`, and track 1 with `OMNI HARP`.

| Control | Does |
| --- | --- |
| Black keys, left to right | F, C, G, Dm, Am, Em, G7, E7, D7, Bb, A7 |
| ENV / LFO / both held, then a black key | that root as minor / 7th / minor 7th |
| White keys | 16 strings, each locked to a note of the last chord, rising left to right |
| OCT- / OCT+ | move the strings by octaves |
| REC while the chord track is selected | records chords on it and strums on the strings' track |

* Chords sound while the key is held, one at a time. For latched chords turn on the chord track's ARP HOLD.
* The chord track's arpeggiator and STRUM apply to the chords, which makes a simple auto-accompaniment.
* With CHORD set to OMNI, tap ENV or LFO on its own to open its pages.
* Recording in OMNI uses the tempo as set (no free-tempo first take). A string pressed on REC READY starts it.
* A recorded step holds up to 4 notes per track.
* For drums, select track 4.

## WAVE engine

Choose it like any engine, or browse the `WT …` and `OMNI …` presets. The easy way to play with it: select the
track and press **HOME twice** for the WAVE screen above. (The same eight values are on EDIT 1 and EDIT 2.)

| Knob | Does |
| --- | --- |
| TABL | SHAPES, SMEAR, FOLD, LOWPASS, STRETCH, PULSES, VOWELS, DIGITAL |
| POS | position in the table (the ENV and LFO "SHP" depths modulate it) |
| WARP / AMT | OFF, SYNC, FORM, QUANT, BEND, SQZ, PW and the amount |
| UNI | detune of three oscillators (0: one) |
| CUT / RES | low-pass filter |
| WENV | envelope to warp amount |

Your own wavetables: [wavetables/README.md](wavetables/README.md).

### What is not Vital

Vital is a desktop synthesizer and its code cannot run on this chip. WAVE is a small fixed-point rewrite of its
oscillator ideas. It has no modulation matrix, second filter, effects or preset loading, and spectral morphs are
baked into tables instead of running live. This project is not Vital and is not endorsed by its author.

## Other differences from SLOOP

To fit the wavetables in flash, the BASS, VIBES, HORNS, STRGS and FLUTE sample sets keep one recording each and
PIANO keeps two, so they sound less natural far from that pitch. Drum sounds are unchanged. The web editor's
simulated (mock) device does not list WAVE; a connected FM-1 reports its own engines.

## Credits and licence

GPL-3.0-only, no warranty. See [LICENSING.md](LICENSING.md). Based on SLOOP (isod89) and Felucca (Leo Kuroshita,
Hügelton Instruments), FoMni (Charles Vestal) and Vital (Matt Tytel).
