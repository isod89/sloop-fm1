<p align="center"><img src="assets/logo/spool-logo.svg" alt="SPOOL" width="460"></p>

<p align="center"><b>Dub and drone for the M-VAVE FM-1.</b><br>
A four-track groovebox firmware with an echo you can play, rooms to play back into, drones that ring by themselves, and drums that sit behind the beat.</p>

<p align="center">
<a href="#whats-new-since-sloop-285"><b>What's new</b></a> ·
<a href="#try-it-in-your-browser">Try it in your browser</a> ·
<a href="SPOOL.md">Manual</a> ·
<a href="#install">Install</a> ·
<a href="#credits-and-thanks">Credits</a>
</p>

---

**SPOOL 1.0 is a modified version of [SLOOP 2.8.5](https://github.com/isod89/sloop-fm1)** by isod89, which is based on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita / Hügelton Instruments. It is free and open source (GPL-3.0). Everything SLOOP does is still here and works the same way. The name is SLOOP rearranged, and what a tape echo runs on.

The new parts follow two people behind the desk: **Zak (Kazuyuki Matsumura)**, who mixed Fishmans live as if the desk were an instrument, and **John "Spud" Murphy**, who builds Lankum's walls of sound by playing drones back into real rooms. Fontaines D.C., Wednesday, Radiohead and J Dilla shaped the rest.

> **Status: not yet run on an FM-1.** It builds for the device and is tested on computers only. Try it in your browser first, and save a backup before you install it.

> **Nothing changes until you turn it on.** With every new setting where it starts, SPOOL sounds identical to SLOOP 2.8.5, sample for sample. The one exception is the metronome, which is about half as loud.

## Contents

1. [What's new since SLOOP 2.8.5](#whats-new-since-sloop-285)
2. [Screens](#screens)
3. [Everything it does](#everything-it-does)
4. [Try it in your browser](#try-it-in-your-browser)
5. [Install](#install)
6. [Your first beat in 60 seconds](#your-first-beat-in-60-seconds)
7. [The controls](#the-controls)
8. [The web editor](#the-web-editor)
9. [Troubleshooting](#troubleshooting)
10. [Specifications](#specifications)
11. [Documentation](#documentation)
12. [Building and tests](#building-and-tests)
13. [Credits and thanks](#credits-and-thanks)
14. [Licence](#licence)

---

## What's new since SLOOP 2.8.5

| | SLOOP 2.8.5 | SPOOL 1.0 |
| --- | --- | --- |
| **Delay** | clean | clean, or a **tape loop** that bends, wears and feeds itself |
| **Reverb** | one hall | hall, **church** or **spring**, with an octave below and dirt fed into the room |
| **Inserts per track** | 8 | 12: also **SUB, DRONE, SMASH, TAPE** |
| **Timing** | swing, and a nudge per step | also **early / late** per track and per drum sound, swing per drum sound, **HUMAN** |
| **Step conditions** | fill only, no fill | also **2nd time**, and a **chance** per step |
| **Tuning** | equal | equal, **pure** or **loose** |
| **Sections** | 4 (A–D) | **8 (A–H)**, and each track can take its pattern from any of them |
| **Section changes** | at once | at once, or **morphed** over 1 to 32 bars |
| **Beyond four tracks** | – | **bounce** the loop into a sample slot and play over it |
| **Drum sounds, on the FM-1** | tune, decay | also level, pan, echo and reverb on / off, and a page to build your own kits |
| **FM6 patches** | edited in the web editor | also on the FM-1 |
| **Metronome** | one fixed level | quieter, with its own level |
| **Sounds** | 153 | 160 |

### Dub

- **TAPE** turns the delay into a tape loop. Change the time or the tempo and the pitch bends as the tape catches up. Each repeat comes back darker, thinner and more saturated. Push the feedback past about 88 % and it feeds itself, held so it cannot blow up.
- **TOREV** sends the echo on into the reverb.
- **THROW** can catch the selected track only, and **MUTE: DUB** cuts a track dry while its echoes ring on.
- Single drum sounds can stay out of the echo or the reverb: snare in, kick out.

### Rooms and walls

- **CHURCH**: a large stone room, with **LOW** (the room also hears an octave down), **DIRT** (it hears a distorted copy) and **MIC** (near to far). The dry sound stays clean, as when a part is played back into a real room.
- **DRONE**, an insert: four strings, tuned to your key, that ring with whatever you play. Past 95 % they howl like an amp.
- **GLUE** presses the whole mix through one compressor. **WIDTH** narrows or widens it. **AIR** steps every track but the selected one back into the room.
- **TEMPR: PURE** tunes chords and drones to the key with no beating.

### Feel

- **LATE** moves a track, or a single drum sound, ahead of or behind the beat. **HUMAN** puts every hit slightly off, differently on every pass.
- Straight hats over a dragging snare: each drum sound has its own swing.
- **CHANCE** and **2ND TIME** keep a loop from repeating itself exactly.

### Songs

- **Eight sections.** Hold SAVE: white keys 1–4 play A–D and 9–12 play E–H.
- **A pattern per track:** hold SAVE and turn KNOB 1–4 to bring in that track's notes from another section, under the sound it has now.
- **MORPH** glides from one section's sound to the next.
- **BOUNCE** records the loop, effects included, as a bed under the mix, a playable sound, or 16 chops on the drum keys. All four tracks are free again.

### Less friction

- The SECTION page saves and loads while the loop plays; it used to make you stop first. What you store is written for good about three seconds after you stop.
- Kits and FM6 patches can be made on the FM-1, without the web editor.
- **PAGES: MAIN** (HOME menu → SCREEN) hides the pages a loop does not need.
- **CLICK** (GLO → DRUMS) sets the metronome's level.

### Seven new sounds

**DUB BASS, WORN EP, HARMONIUM, HURDYGURDY, TRON STR, ONDES, FEEDBACK.**

How to play all of it, with starting points for each band: **[SPOOL.md](SPOOL.md)**. What changed in SLOOP up to 2.8.5: [SLOOP.md](SLOOP.md#new-in-28).

## Screens

<p align="center"><img src="assets/screens/spool-1.0-screens.png" alt="Twelve SPOOL screens: the tracks, DUB, CHURCH, SPACE, the DRONE insert, TUNING, FEEL, the drums' FEEL and SENDS, sections A to H, BOUNCE and the FM6 PATCH page" width="820"></p>

<p align="center"><sub>Row by row: the four tracks, the DUB, CHURCH and SPACE pages · the DRONE insert, TUNING, FEEL, and the timing of each drum sound (the snare 10 ms early) · each drum sound's sends, sections A–H with B up next, BOUNCE, and an FM6 patch edited on the FM-1.</sub></p>

## Everything it does

The new parts above sit on top of all of SLOOP:

- **Four tracks:** three synths that share 8 voices, and a drum machine with 16 sounds on the white keys.
- **Twelve engines:** analog, 4-operator FM, 6-operator FM with DX7 patches, phase distortion, three-oscillator, tonewheel organ, formant voice, granular, lo-fi chip, sampler, physical models and noise.
- **Played, not programmed:** hold a button and the 16 white keys change job. FX gives 27 punch-in effects, ARP note repeat, SEQ steps, SEL key and chords, GLO the mix, EDIT erase, SAVE the song.
- **Recording that follows you:** play freely, press REC on the "1", and the loop sets the tempo.
- **A deep sequencer:** 64 steps a track, each with its own length and division, parameter locks, ratchets, nudges, ties, slides and a piano roll.
- **37 drum kits**, plus your own from samples or synthesis.
- **Your own samples:** four slots of about 7.4 seconds, with chopping in the web editor.
- **Connected:** USB MIDI in and out, MIDI in on the 3.5 mm jack, MIDI clock, MIDI learn, and USB audio to a computer or phone.
- **Safe:** autosave, undo and redo, full backup and restore, and USB rescue.

[GUIDE.md](GUIDE.md) is SLOOP's complete guide to all of this: every button, page and combination. It still applies.

## Try it in your browser

You don't need an FM-1. The simulator runs the whole firmware on your computer, with its real screen, knobs, buttons, keys, storage and sound:

```sh
sh tools/sim/run.sh
```

Then open **http://127.0.0.1:8792**. The menu at the top has six example loops, one for each idea, with a short list of what to turn.

It has been run on macOS only, and needs a C compiler and Python 3 with Pillow (`pip3 install pillow`). It cannot show the FM-1's processor limit, USB or MIDI, and its panel layout is approximate.

## Install

> Custom firmware is installed at your own risk. No warranty. SPOOL has not yet run on an FM-1.

**1. Back up.** Connect the FM-1 by USB, open the web editor of the firmware it runs now, and save a backup.

**2. Get the package, `felucca.fwsc`.** There is no SPOOL release yet. Either take it from the latest successful **Build SPOOL** run under this repository's [Actions](../../actions) tab (the file `spool-fm1`, signed in to GitHub), or [build it yourself](BUILDING.md).

**3. Install it** with a USB **data** cable plugged straight in, no hub, and every other MIDI app closed.

From a terminal:

```sh
pip3 install mido python-rtmidi
python3 tools/fm1_install.py felucca.fwsc
```

Or from Chrome or Edge, with a local copy of the installer page:

```sh
python3 web/make_site.py felucca.fwsc 1.0 build/site
python3 -m http.server 8766 --bind 127.0.0.1 --directory build/site
```

and open **http://localhost:8766/webapp/installer/**. SLOOP's own online installer installs SLOOP, not SPOOL.

**4. Wait** for *done*. The FM-1 restarts on the SPOOL logo. Unplug it and plug it back in once, so the computer finds its USB audio input. Your sections, presets, samples and settings from SLOOP 2.8.5 load as they are.

**If something goes wrong**

- **The install was cut off:** the FM-1 stays in update mode. Run the install again and it finishes.
- **It misbehaves or doesn't start:** hold **OCT−** alone while switching on (USB RESCUE), then install SLOOP or SPOOL again.
- **It does nothing at all:** recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

**Going back**

- **To SLOOP 2.8.5:** install its package, [docs/firmware/sloop-2.8.5.fwsc](docs/firmware/sloop-2.8.5.fwsc), the same way. It opens sections A–D and does not see E–H, so copy what you need into A–D first.
- **To the official firmware:** see [SLOOP's guide](GUIDE.md#going-back-to-the-official-firmware).

## Your first beat in 60 seconds

1. **ALGORITHM** to track **4** (orange, drums). The white keys are 16 drum sounds; **PRESETS** picks a kit (try *808* or *BOOMBAP*).
2. Press **REC** and play a beat freely, at your own tempo. Hold **OCT−** while you hit for ghost notes, **OCT+** for hard ones.
3. **Press REC on the "1" after your last bar.** The loop closes, its length sets the tempo, the hits snap to the grid and it plays at once. (Prefer a set tempo, or a count-in? Turn KNOB 1 and KNOB 3 on the REC screen before you start.)
4. **REC** again while it plays: you record on top. Hold **ARP** and hold the hat key for a hat roll.
5. **ALGORITHM** to track **1**, **REC**, play a bass line. Hold **SEL** and press the key of your song; on track 2, hold SEL and turn **KNOB 1** to *7TH*: every white key now plays a chord.
6. Hold **FX** and press a key (white or black) for a punch-in effect; still holding FX, turn **KNOB 2** for DUST, **KNOB 3** for DUCK.
7. A mistake? Hold **EDIT** and press **OCT−**: undo.

## The controls

| Control | What it does |
| --- | --- |
| **MASTER** | volume (and the USB audio level, if USB AUDIO is on MASTER) |
| **SELECT** | on HOME and inside a layer: tempo · on a page: the previous / next page of its group · DRUMS: grid / kit |
| **ALGORITHM** | the selected track: 1 · 2 · 3 (synths) · 4 (drums) |
| **PRESETS** | the selected track's sound, or the drum kit |
| **KNOB 1–4** | what the four dials at the bottom of the screen show, each in its colour |
| **OCT− / OCT+** | octave (both: back to 0) · on the drum track, held: ghost / hard hits |
| **FX · SEL · ENV · LFO · EDIT · GLO** (top row) | tap: their pages · hold FX, SEL, EDIT, GLO: a layer. **SEL** is the second button of the top row, between FX and ENV (not the SELECT knob) |
| **HOME** | the TRACKS screen · on it: the full-screen visualiser (SELECT: 12 styles; HOME again closes it) · hold: the menu · tapped while a layer is held: lock it |
| **SAVE** | on TRACKS: the SONG screen · elsewhere: the SAVE pages · hold: the song layer, sections **A–H** |
| **ARP · SEQ** | tap: their pages · hold: note repeat · steps |
| **PLAY** | start / stop all four tracks; its light flashes on every beat |
| **REC** | playing: record now / stop · stopped: arm (the REC screen) · hold: clear the track |
| **EDIT + OCT− / OCT+** | undo / redo |

Colours: **blue** track 1 and KNOB 1, **green** 2, **yellow** 3, **orange** 4 (drums). White is what you touch; red is recording.

Hold **HOME** for the menu: the screen's colours, PAGES, the button lights, the speaker's low cut, USB audio, calibration and ABOUT.

## The web editor

The editor in this repository knows SPOOL's new pages, inserts and sections. Serve it with the two commands under [Install](#install), then open **http://localhost:8766/webapp/editor/** in Chrome or Edge with the FM-1 on USB, and press **Connect**.

It edits every parameter live, and adds what a small screen can't: a piano roll, MIDI file import and export, sample chopping, drum kits from your own WAV files, DX7 cartridges, a LIVE page for playing a set, and **backup and restore** of everything on the FM-1, sections E–H included.

Every page of it is described in [GUIDE.md](GUIDE.md#24-the-web-editor), and its protocol in [web/EDITOR_PROTOCOL.md](web/EDITOR_PROTOCOL.md).

## Troubleshooting

**The echo will not stop.** With TAPE up, feedback past about 88 % feeds itself. Turn **FDBK** down (FX → DLY).

**Notes drop out in a busy mix.** The FM-1 watches its own load and fades out the least important note when it is nearly full. Bounce some parts, or turn off an insert.

**A section is gone after switching off.** It was stored while the loop played. Stop, and wait about three seconds before you switch off.

**A new page is missing.** HOME menu → SCREEN → **PAGES** is on MAIN. Set it to ALL.

**The FM-1 is not found.** Use Chrome or Edge, a data cable and no hub, allow MIDI access, and close every other app or tab that uses MIDI.

More, on MIDI, USB audio and recording: [GUIDE.md](GUIDE.md#25-backup-rescue-going-back-troubleshooting).

## Specifications

| | |
| --- | --- |
| Tracks | 3 synth parts (8 voices shared) + drums (16 sounds, 6 voices), plus a bounced bed |
| Sounds | 160 presets on 12 engines, 32 user presets, a bank of 27 FM6 patches with DX7 import |
| Drum kits | 37 (5 sampled, 32 synthesised), plus USR1–USR4 and USR3+4 from samples and SYN1–SYN4 of your own |
| Sequencer | 64 steps per track, own length and division (1/32 to two bars); chords, ties, slides, ratchets; 24 parameter locks per track; micro timing in 1/64 of a step; fill, 2nd time and chance |
| Song | 8 sections (A–H), a pattern per track from any section, morph over 1–32 bars; an order of up to 16 entries of 1–64 bars |
| Effects per track | drive, filter, slicer, one of 12 inserts with dry / wet, sends to chorus, delay and reverb |
| Effects on the mix | 27 punch-in effects, tape echo, three rooms, DUST, DUCK, DJ filter, GLUE, WIDTH, TEXTURE, limiter |
| Audio | 44.1 kHz, fixed point, on both of the FM-1's cores; USB audio at 44.1 or 48 kHz |
| MIDI | USB in and out, 3.5 mm TRS in, clock in and out, MIDI learn |
| Room on the FM-1 | 574,900 of 581,564 bytes of program storage used |

## Documentation

- **[SPOOL.md](SPOOL.md)**: everything new, how to play it, and a starting point for each band
- [GUIDE.md](GUIDE.md): SLOOP's complete guide, every button and page, with a cheat sheet
- [SLOOP.md](SLOOP.md): SLOOP's manual, and what changed in each of its versions
- [DEMARRAGE-RAPIDE-FR.md](DEMARRAGE-RAPIDE-FR.md): SLOOP's quick start in French
- [BUILDING.md](BUILDING.md): building, options and tests
- [web/EDITOR_PROTOCOL.md](web/EDITOR_PROTOCOL.md): the editor's SysEx protocol
- [LICENSING.md](LICENSING.md): the licences of the code and the assets

## Building and tests

Every push to the working branch builds the FM-1 package and runs the whole test suite on GitHub ([the workflow](.github/workflows/build-spool.yml)). To build it yourself you need JieLi's toolchain and three files of its AC79 SDK: see [BUILDING.md](BUILDING.md).

`tests/run_tests.sh` needs no FM-1. It compares 189 renders with their stored results, 182 of them SLOOP 2.8.5's own, unchanged. It also checks the processor cost, the sequencer's timing, the screens and buttons, storage, the update process, MIDI, USB audio and the web pages.

Contributions are welcome. Keep the style of the code around your change, add a test when you can, and please don't report SPOOL's bugs to SLOOP or Felucca.

## Credits and thanks

SPOOL stands on other people's work. First of all **[SLOOP](https://github.com/isod89/sloop-fm1)** by **isod89**: the groovebox itself, its layers, sequencer, drum machine, sounds, song mode and web editor. If you like SPOOL, follow SLOOP.

SLOOP's own credits, all of which apply here:

- **[Felucca](https://github.com/hugelton/Felucca)** by **Leo Kuroshita** (@kurogedelic) / **Hügelton Instruments** — the engines, the sequencer, the editor, the installer, in 2.3 the USB audio input, the MIDI clock, the knob reading and many fixes, in 2.4 the FM6 engine and its DX7 patch editor (Felucca 1.0 / 1.0.1), and in 2.6 the INSERT effects, LFO 2 (SYNC / TRIG / POL), ENV SYNC, the ANALOG filter types, note LEN and step velocity, MIDI LEARN, the live drum mutes, the latched-arp fix (#191), the 1/4D delay and REV / ECHO THROW (Felucca 1.4 / 1.4.1 / 1.5 / 1.5.1), and in 2.7 the arp modes REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK and CHORD, and ORD in the order you pressed (Felucca 1.4 / 1.5.1). Thank you.
- **The Felucca community, who asked for those features first** (Felucca discussions and issues): **Wulgaren** (insert effects with dry / wet, #78; the arp report, #191), **etyrnal** (the lo-fi bit effect, #177; envelopes in note values, #175), **benjaminguerrer** (LFO sync, #154), **gospodindilly-ops** (the ANALOG filter types, #104), **Armstrong1980** (#178) and **oMauNaProducer** (#173) (note length, step velocity), **lostfictions** and **planist79** (MIDI LEARN, #170).
- **@renebohne** — the played-note key lights (pull request #11) and, in 2.6, MIDI Program Change (Felucca pull request #179).
- **ChanceTheMaker** and **keremimo** — the TRS MIDI input fix (Felucca Salt) and contributions to the MIDI clock.
- **andrerezemini** ([sloop-lab](https://github.com/andrerezemini/sloop-lab)) — in 2.7 the sound on the FM-1's second core and 38 KB of RAM back (pull request #111), on the dual-core start of **Charles Vestal** ([X0X](https://github.com/charlesvestal/fm1-x0x)) and **keremimo** ([Melodee](https://github.com/keremimo/melodee)).
- **juanjiant-bit** ([JIANT FM](https://github.com/juanjiant-bit/JIANT)) — in 2.7 the progressive knob acceleration (KNOB ACCEL) and the LEVEL / PAN glide come from JIANT's.
- **renebohne** — in 2.7 MIDI CC 74 sweeps each engine's own cutoff or brightness, after his pull request #71 (Felucca 1.1.5's standard CC map).
- **@ordenador** (Mario Faúndez Vidal) — the web editor's local audio preview: the firmware's own engines and sequencer in the browser (WebAssembly), with the playable piano / pads and the inline sequence editing (pull request #120).
- **Everyone who installed SLOOP, made music with it, commented, reported a bug or asked for a feature** — most of each update comes from your messages: parameter locks, DX7 patches, dotted delays and longer steps (2.4); in 2.6 a MIDI channel per track, sustain and pitch bend, step entry from a MIDI keyboard, TEXTURE, the fixed crackles, the web editor bug with the same value on two tracks, and the MIDI learn backup. You asked, tested and reported them.
- Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi (all CC0). Font: Terminus and Terminus Bold (SIL OFL 1.1). Icons: Fukiai (MIT, Hügelton Instruments). PHASE engine after CrispyZebra (GPL); VOICE after klattsch (MIT); FM6: msfa from Dexed by Google Inc. and Pascal Gauthier (Apache-2.0).
- Interface ideas after teenage engineering's pocket operators and EP-133, Elektron's step entry and Akai's MPC (swing, note repeat, erase).

SPOOL is not connected with any of the artists, bands or engineers it names.

## Licence

Code: GPL-3.0-only (see [LICENSE](LICENSE), and [LICENSING.md](LICENSING.md) for the assets). No warranty. M-VAVE and FM-1 are trademarks of their owners; SPOOL is not affiliated with M-VAVE, teenage engineering, Elektron or Akai. Drum kit names describe styles, not products.
