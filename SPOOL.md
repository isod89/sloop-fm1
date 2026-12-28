<p align="center"><img src="assets/logo/spool-logo.svg" alt="SPOOL" width="420"></p>

# SPOOL 1.0

**Dub and drone for the M-VAVE FM-1.** SPOOL is [SLOOP 2.8.5](SLOOP.md) with an echo you can play, rooms you can feed, drones that ring by themselves, drums that sit behind the beat, and eight sections instead of four. The name is SLOOP rearranged, and what a tape echo runs on.

The ideas come from two people behind the desk: **Zak (Kazuyuki Matsumura)**, who mixed Fishmans live as if the desk were an instrument, and **John "Spud" Murphy**, who builds Lankum's walls of sound by playing drones back into real rooms, clean, distorted and an octave down.

Everything SLOOP does is still here and works the same way, so [SLOOP.md](SLOOP.md) and [GUIDE.md](GUIDE.md) still apply. This page covers only what is new.

> **Status: not yet run on an FM-1.** It passes SLOOP's own test suite and the new tests on a computer. A build for the device and a first run on hardware are still to come. Save a backup before you install it.

> **Nothing changes until you turn it on.** With every new setting where it starts, SPOOL's sound is identical to SLOOP 2.8.5, sample for sample. The one exception is the metronome, which is about half as loud (GLO → DRUMS → CLICK).

## The new pages at a glance

| Where | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **FX → DUB** | TAPE | TOREV | THROW | MUTE |
| **FX → CHURCH** | ROOM | LOW | DIRT | MIC |
| **FX → SPACE** | AIR | WIDTH | GLUE | MORPH |
| **FX → INSERT** | type: also **SUB, DRONE, SMASH, TAPE** | its three values | | |
| **GLO → FEEL** | LATE1 | LATE2 | LATE3 | HUMAN |
| **GLO → TUNING** | TUNE | TEMPR | | |
| **GLO → DRUMS** | CLICK (metronome level) | level | reverb | delay |
| **SAVE → BOUNCE** | SLOT | BARS | AS | BOUNC (turn twice) |
| **DRUMS → SOUND** | sound | TUNE | DECAY | LEVEL |
| **DRUMS → SENDS** | sound | echo on / off | reverb on / off | PAN |
| **DRUMS → FEEL** | sound | LATE | SWING | HUMAN |
| **DRUMS → SYNTH** (SYN kits) | sound | which value | the value | start from a factory sound |
| **EDIT → PATCH** (FM6) | operator or voice | which value | the value | STORE |

**Too many pages?** HOME menu → SCREEN → **PAGES: MAIN** keeps the ones a loop needs and hides the rest. They keep working.

## Dub: the echo as an instrument

- **TAPE** turns the clean delay into a tape loop. Change TIME or the tempo and the pitch bends as the tape catches up. Each repeat gets darker, thinner and more saturated.
- **FDBK past about 88 %**, with TAPE up, makes the echo feed itself. It is held, so it cannot blow up, but it will not stop on its own. **To stop a runaway echo, turn FDBK down.**
- **TOREV** sends the echo on into the reverb, so each repeat goes further away.
- **THROW: TRACK** makes the REV / ECHO throws (FX + OCT− / OCT+) catch the selected track only, not the whole mix.
- **MUTE: DUB** makes a mute cut the dry sound and leave its echoes ringing.
- **DRUMS → SENDS** takes single drum sounds out of the echo or the reverb: snare in, kick out.

## Church: playing back into a room

- **ROOM**: **HALL** is SLOOP's reverb. **CHRCH** is a large stone room. **SPRNG** is a spring tank, with the drip.
- **LOW** feeds the room an octave down as well. **DIRT** distorts what goes into it. The dry sound stays clean, which is the reamping trick.
- **MIC** moves the microphones back, from near to far (CHRCH only).
- **AIR** (SPACE page) steps every track but the selected one back into the room. Select the singer, and the band moves behind.
- **WIDTH** narrows or widens the mix. **GLUE** presses it all through one compressor: quiet things come up, loud things hold still.

## Four new inserts

One insert per track, drums included, with dry / wet on INSERT 2.

| Type | What it is | Values |
| --- | --- | --- |
| **SUB** | the same part an octave down | DIRT, TONE, SQSH (how hard it is squashed) |
| **DRONE** | four strings that ring with whatever you play | TUNE (ROOT, 5TH, 4TH, MINOR, MAJOR, 2ND, 7TH, NOTE), RING, TONE |
| **SMASH** | a crushed room compressor, good on drums | SMASH, PUNCH, PUMP |
| **TAPE** | a worn cassette | WOW, FLUTR, AGE |

DRONE tunes to the key set on the SEL page. On **NOTE** it follows the last note instead. **RING above 95 %** howls like an amp feeding back, and dies away about five seconds after the track stops.

## Feel: behind the beat

- **LATE1–3** move a synth track early or late. **DRUMS → FEEL** does the same for each drum sound, and gives each its own swing: straight hats over a dragging snare.
- **HUMAN** puts every hit slightly off, in time and force. It is different every pass.
- **CHANCE**, in the step sheet (hold **OCT+** on a step), is how often a step plays.
- **2ND TIME**, on the sheet's FILL row, plays a step on every other pass only.

## Tuning

**TEMPR: PURE** tunes chords and drones to the key on the SEL page with no beating, the way pipes and fiddles over a drone sit. **LOOSE** leaves every note a few cents out, like a band that tuned by ear.

## Eight sections, faster to save

- Hold **SAVE**. White keys **1–4** play sections A–D and **9–12** play **E–H**.
- Keys **5–8** store into A–D as before. For any section: key **15**, then the section's key.
- **You can save and load while the music plays.** What you store is kept in memory, and written for good about three seconds after you stop. **Stop before you switch off**, or it is lost.
- **A pattern per track:** hold SAVE and turn **KNOB 1–4** to give that track the pattern it has in another section. It brings the notes only, not the sound.
- **MORPH** (SPACE page) glides from one section's sound to the next over 1 to 32 bars.

## Bounce: more than four tracks

**SAVE → BOUNCE** records your loop, effects included, into one of your four sample slots.

- **BED** plays it back under the mix, in time and following the tempo. All four tracks are free again.
- **LOOP** makes it a sound for a track. An octave down, it plays at half speed.
- **CHOPS** cuts it into 16 pieces, one per drum key.

It plays the loop once before recording, so the tail of the last bar is there at the first. Then the music stops while it writes. If the slot is in use, it asks first. Long loops are recorded at a lower quality to fit: at 90 BPM, 1 bar is full quality, 4 bars is a quarter of it, and 8 bars is too long.

## Seven new sounds

After SLOOP's own in the PRESETS list: **DUB BASS, WORN EP, HARMONIUM, HURDYGURDY, TRON STR, ONDES, FEEDBACK**.

## Starting points

**Lankum: a wall from one chord.** HARMONIUM on track 1, holding root and fifth. HURDYGURDY on track 2, one low note. TEMPR PURE, ROOM CHRCH, LOW 60 %, DIRT 40 %, MIC well up. Bounce four bars as a BED, then play over it. MORPH 16 bars into a section with everything up.

**Fishmans: the desk is the fifth member.** DUB BASS and a dry kit. TAPE 60 %, TIME 1/8D, TOREV 40 %, THROW TRACK, MUTE DUB. Take the kick out of the echo (DRUMS → SENDS). Mute the drums for a bar and let the echoes play. AIR 30 % with the lead selected.

**J Dilla: the grid is a suggestion.** Boom-bap kit. Snare LATE −1 or −2 (rushing), hats SWING off, kick LATE +1, HUMAN 20 %. WORN EP a little late on LATE2. SMASH on the drums at half mix. Bounce a bar as CHOPS and replay it out of order.

**Fontaines D.C.: drive and nerves.** PLUCK BASS with SOFT drive, straight eighths. FEEDBACK holding one note through the verse. SPRNG on the reverb, GLUE 50 %. Leave HUMAN near 10 %: tight, not perfect.

**Wednesday: pretty, then not.** STEEL GTR with INSERT TAPE in section A. In section B the same part with FUZZ and FEEDBACK under it. MORPH off, so it hits at once.

**Radiohead: machines that drift.** ONDES as the lead with a long GLIDE. WORN EP with a CHANCE of 70 % on some steps, 2ND TIME on others. GRAIN from a bounced LOOP an octave down. TEMPR LOOSE.

These settings are starting points, chosen from how each record sounds. They are not measurements of the records.

## Try it without an FM-1

`sh tools/sim/run.sh` runs the whole firmware on your computer, with its screen, knobs, buttons, keys and sound. Open **http://127.0.0.1:8792** in a browser. It has an example loop for each idea above. It needs a C compiler and Python 3 with Pillow. It does not show the FM-1's processor limit, USB or MIDI.

## Before you install: back up

1. Connect the FM-1 by USB and open **the web editor for the firmware it runs now**, in Chrome or Edge.
2. Projects → **Backup**. Keep the file somewhere safe. It holds your loop, sections, presets, kits and samples.

## Install

1. Get `felucca.fwsc`, either a release or your own build ([BUILDING.md](BUILDING.md)).
2. In a terminal, in this folder:

```
pip3 install mido python-rtmidi
python3 tools/fm1_install.py build/felucca.fwsc
```

3. Wait for *done*. The FM-1 restarts on the SPOOL logo. Don't unplug it before that.

Your sections, presets, samples and settings from SLOOP 2.8.5 load as they are.

## If something goes wrong

- **The install was cut off:** the FM-1 stays in update mode. Run the install again and it finishes.
- **It starts but misbehaves, or doesn't start:** hold **OCT−** alone while switching on (USB RESCUE), then install SLOOP or SPOOL again.
- **It does nothing at all:** recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).
- **Notes drop out in a busy mix:** the FM-1 watches its own load and fades out the least important note when it is nearly full. Bounce some parts, or turn off an insert.

**Going back to SLOOP:** install SLOOP 2.8.5 the same way. It opens A–D and does not see E–H. Copy what you need into A–D first.

Custom firmware is installed at your own risk. No warranty.

## Credits and licence

SPOOL is based on [SLOOP](https://github.com/isod89/sloop-fm1) by isod89, which is based on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita / Hügelton Instruments. All of [SLOOP's credits](SLOOP.md#rescue-going-back-credits) apply. GPL-3.0.

SPOOL is not connected with any of the artists or engineers named here. M-VAVE and FM-1 are trademarks of their owners.
