<p align="center"><img src="assets/logo/sloop-logo.png" alt="SLOOP" width="480"></p>

# SLOOP 2.8.5

**A live groovebox firmware for the M-VAVE FM-1 — for any style.** Four tracks — three synths and a drum machine with 16 sounds on the white keys — twelve synthesis engines (six-operator FM with DX7 patches, and now physical models and noise), 153 sounds, 37 drum kits (808, 909, trap, phonk, house, techno, UK garage, jungle, amapiano, reggaeton, synthwave, chiptune, ambient, jazz…), your own samples, ghost notes and ratchets, parameter locks, micro timing and fills, note repeat, one-key chords, 27 punch-in effects, a vinyl / sidechain / DJ-filter master, and a teenage-engineering-style screen that always shows what your hands can do next. No factory patterns, nothing to load: everything you hear, you play.

SLOOP is free and open source (GPL-3.0), based on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita / Hügelton Instruments.

> **Status:** 2.8.5, running on the FM-1. Still a beta: install at your own risk, and please report what you find (GitHub issues).

> **2.8.5:** FM-1 units with the newer UC25HQ80 flash chip (sold from late 2026, mostly on AliExpress) were taken for an unknown chip: projects stayed in RAM ("flash error") and the update loader refused to install. Both chips are known now.
>
> **2.8.4:** a bug-fix release. no more distortion at the end of notes, 3.5 mm and USB; UNISON no longer stacks its voices in phase; PHYS strings in tune; NZ ARCADE, SAMPLE and GRAIN follow the top keys; a firm press on a layer button opens its pages; on REC READY a knob changes only its own value; the way back to the official firmware with V16.

> **2.8.3:** hold a note under others. On a POLY track, a note you hold while you play others over it keeps sounding while you record and when you play it back, in a free take too (it used to restart and cut out), it goes on through steps that already have notes when you overdub, and in SEQ → NOTES its LEN now runs on under the notes after it (a long bass under a melody) instead of stopping at *NOTE AHEAD*. On a MONO or LEGATO sound (track 1's 808 BOOM), the screen says *MONO: SET VOICE POLY*. MIDI in: a burst too fast to keep no longer leaves a note stuck. A quick tap on a button no longer flashes its layer page: a layer shows after 0.35 s held (0.14 s before), or at once when you use a key or knob. Drums: on a busy beat the kick (and the other hits) no longer drop out: a drum sound hit again takes its own voice before another's, and the kick is taken last. Samples (SAMPLE, SLICE): a sample played again on a voice still sounding (the same chop again on POLY, every note on MONO, LEGATO or UNISON) now starts from silence with its ATK; it used to start at the level the voice had, with a click, and ATK did nothing. The second core: on some FM-1s it can misread a word under heavy USB traffic (a backup over USB); it now checks every job before running it and refuses a wrong one, and SLOOP goes on with one core until the next power-off instead of crashing (a fault on the second core used to leave the crash screen until a power cycle).

> **2.8.1:** the per-step note sheet (hold **OCT+**) is now a strip along the bottom of the screen instead of a box over the sequencer, so the piano roll and the drum grid stay fully visible; and it reopens on the row you last used, for a quick MOVE.

> **Looking for one control?** [GUIDE.md](GUIDE.md) is the complete guide: every button, key combination, layer, page and editor page, with a [one-page cheat sheet](GUIDE.md#26-cheat-sheet).

### New in 2.8

3,000 of you now follow SLOOP — thank you. 2.8 is a deeper way to write and shape your music, and most of it comes from your comments and reports.

- **A NOTES editor: a piano roll for the synth tracks.** SEQ → **NOTES**: write and edit notes step by step. KNOB 1 picks the notes (a chord's notes one at a time), KNOB 2 the pitch, KNOB 3 the length, KNOB 4 the force; PRESETS zooms, EDIT deletes. Hold **OCT+** on a step for its sheet: SLIDE, NUDGE, FILL, MOVE, COPY, DELETE. Thanks to everyone who asked for it.
- **The same per-step sheet on the DRUMS grid.** Hold **OCT+** on a drum step for RATCHET, NUDGE, FILL, MOVE, COPY, DELETE — the groove, shaped step by step, without leaving the grid.
- **The playing section on screen.** The TRACKS screen now shows which section — **A to D** — is playing, in its own colour, so you always know where you are in the song.
- **Filter resonance.** The per-track filter gains a **RESO** control, 0 (clean, as before) to 10 (AUDIO → **FILTER RESO**): from a gentle tilt to a singing, squelchy sweep.
- **The FX filter on the drum track too.** The FX → **FILTER** page now works on drums: sweep and shape the whole kit, live, like any synth track.
- **Drum TUNE on the noise sounds.** **TUNE** now shapes the brightness of the tone-less sounds (closed hats, shakers, claps) on the synthesised kits, not only the pitched ones.
- **A smoother punch-in.** A settable fade-in and out for the 27 punch-in effects, from instant to about a third of a second: hold **FX**, then **SELECT**. The old extra MASTER 2 page is gone.
- **MIDI Bank Select (CC 0).** Reach every preset past the 128 Program Change range — the rest of the factory sounds, then your own user presets by slot — from a controller or a DAW.

**Fixed.** **USB RESCUE** (hold **OCT-** at power-on) now opens reliably — the key matrix is powered before the early scan. The browser installer finds the FM-1's update loader **by its handshake** instead of its port name, so a loader that Windows renames to a generic MIDI port is still found, and the old MIDI ports are closed properly. The external **MIDI clock** reads steadier (the tempo is the average of the last beats). The SONG sections take the current theme's colours. The in-browser **return-to-stock** option was removed because it is not reliable on every system — use M-VAVE's own updater **M-UPGRADE** to go back to the official firmware.

Projects, autosaves and backups from 2.7 load as they are, and a project saved in 2.8 opens in 2.7 too (no format change). The USB-RESCUE fix is in the firmware, so it only helps once 2.8 is installed.

### New in 2.7

- **Two cores: room for more.** The sound is now computed on both of the FM-1's processor cores (andrerezemini, pull request #111, on the dual-core start of Charles Vestal's X0X and keremimo's Melodee): about twice the room before the processor runs out, so many voices and INSERT effects on several tracks no longer crackle. The same sound. On by default; HOME menu → SYSTEM → **2ND CORE** OFF goes back to one core at the next power-on; ABOUT says *2 CORES*. If the second core does not answer at power-on, SLOOP runs on one, as before. 38 KB of RAM came back on the way. Thanks to the viewer who reported the crackles!
- **Fifteen arp modes.** From Felucca 1.5.1: **REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK** and **CHORD** join OFF, UP, DN, UPDN, RND and ORD, and **ORD** now plays the notes in the order you pressed them. Thanks to the viewer who asked!
- **KBD HOLD** (#103). ARP 2 → **HOLD ON** with the arp **OFF** holds the notes you play, without an arpeggio: let go and they go on (a pad, a drone, a chord to play over with one hand). The next note played with no key down replaces them; notes added while keys are down join them. The MIDI note-offs wait too. HOLD OFF, the arp on, another sound or another project end them.
- **The arp keeps going when you change the sound:** loading a preset while the arp runs keeps its settings and the notes it holds. **ARP SWG** works with the sequencer stopped too (#52).
- **Samples that loop.** On the editor's Samples page each file gets a **Loop**: **LOOP** (the whole sample, while the key is held) or **LOOP+TAIL** (the start, the loop while held, then the end after you let go), with the loop's start and end on sliders, snapped to zero crossings so it does not click. A WAV's own loop (its *smpl* chunk) is read. Thanks to the viewer who asked!
- **Tune and shape every drum.** The DRUMS screen has a third page, **SOUND** (EDIT / SEQ tapped, or SELECT): play a key to pick a sound, KNOB 2 **TUNE** (−8 … +7 semitones), KNOB 3 **DECAY** (−4 very short … +3 long), on every kit, the synthesised ones and SYN1–4 (their sound itself) as well as the sampled ones (shorter only). Kept with the project and each section. Thanks to everyone who kept asking!
- **Favourite sounds.** On the PRESETS page, KNOB 4 right adds the sound to your favourites, left removes it: up to 16, at the top of the PRESETS list, so the sounds you play live are a click away. Thanks to the viewer who asked!
- **Record with your timing.** REC screen → KNOB 4 **QUANT off**: a note you play goes into the nearest step and keeps how far off the grid you played it as that step's nudge. The groove stays, and the pattern is still editable step by step.
- **Overdub over held notes.** On a POLY track, a note recorded while held notes of the pattern ring (a pad tied over the bar) no longer cuts them.
- **GLO → MIDI 3**, four new MIDI settings: **FX CH** plays the 27 punch-in effects from a controller or a DAW (notes F3 … G5 on that channel); **DR MAP** **1-16** plays the 16 drum sounds from any 16 notes in a row (GM stays the default); **REMOTE** presses the FM-1's 14 buttons from CC 102 … 115; **CLOCK OUT** (#106) makes the FM-1 the clock master on USB (clock, START, STOP).
- **MIDI CC 74** sweeps each engine's own cutoff or brightness (after @renebohne's pull request #71).
- **Faster knobs.** Turn fast and the value sweeps wider, progressively; slow is still one value a detent (HOME menu → SCREEN → **KNOB ACCEL**, ON by default). LEVEL and PAN glide instead of stepping. After JIANT FM by juanjiant-bit.
- **The editor's LIVE page: a show from the editor.** The new **LIVE** page puts the whole FM-1 under your hands, with the mouse, a finger on a tablet or a phone, or the computer's keys: **PLAY / STOP**, **REC**, undo / redo, **BPM** and **TAP**, swing, where the loop is; **sections A–D** that play from the next bar (the one coming blinks), loop / song, SONG REC, **FILL** while held and **FILL BAR**; a **mixer** strip per track (the sound or kit with ‹ ›, the level fader and its meter, filter, pan, reverb, delay, chorus, drive, mute, solo); the master filter, dust and duck; the **27 punch-in effects** as pads (hold, or LATCH); two octaves of **keys** or the 16 **drum pads** (real MIDI notes on the track's channel: no lag); **full screen**; and shortcuts (Space, 1–4 sections, 5–8 mute, 9 fill, the letter keys play, Shift + them: the effects). It drives the FM-1's own code, so the FM-1 and the page always agree. The mixer and the keys also work with an FM-1 on 2.6.
- **Songs as files, and a playlist.** **Song & sections → Export this song** saves the loop, the sections A–D and their order as one *.sloopsong* file; **Load a song file** puts one back. The LIVE page's **playlist** plays your songs one after the other: tap the next one (or N), it loads in a few seconds with the FM-1 stopped and starts by itself. Save the list as one file for a gig.
- **Steadier on two cores.** At power-on SLOOP raises the two supplies to what M-VAVE's own firmware uses (SYSVDD 1.38 V, VDC14 1.60 V; the boot loader leaves 1.26 V and 1.40 V), so the FM-1s that misread their memory with both cores busy run safely (from X0X 1.0.9 by Charles Vestal). ABOUT shows both.
- **Your own screen colours.** The editor's new **Theme** page: the five screen colours, the background (white too: **Light ↔ dark**), an accent for what you touch, the four tracks' colours and a name, with a preview. **Send** it and it comes after MONO in MENU → COLOR; share it as one line of text.
- **USB RATE** (HOME menu → AUDIO, KNOB 3): AUTO, 44.1 or 48 kHz, for the phones that record the USB audio distorted.
- **Drum MUTE mode stays** when you let go of EDIT (#126): EDIT + a black key, then the white keys mute; a black key again goes back to erasing.
- **SAVE → SECTION** (was PROJECT). The four slots are the song's sections and are now named so, **A–D**, with *SAVED SECTION B*, *LOADED SECTION B*; NEW says *NEW LOOP, A-D KEPT*. The FM-1 holds one song (A–D and their order); to keep several, save an editor backup per song (the editor's **Song & sections** tab, formerly Projects).
- **SELECT counts what it walks:** the page counter shows the pages SELECT goes through (SEQ: STEP 1/2, PATTERN 2/2).
- **USB SERIAL** left the menu: the developer console no longer fits the FM-1's flash. The USB audio input shows on every Mac without it.

Projects, autosaves, presets and backups from 2.6 load as they are; the second core turns on by itself. Going back to 2.6: projects saved in 2.7 open there, without what 2.6 does not have (the new arp modes, KBD HOLD, the drum TUNE and DECAY, your theme, your favourites, MIDI 3), and a looping sample may play differently; keep a backup made before updating.

### New in 2.6

- **Eleven more punch-in effects, on the black keys.** Hold FX: KILL LOW / MID / HIGH (DJ-style band kills), REWIND, OCT UP, FLANGER, AUTO-PAN, FREEZE (the mix held in the reverb), LOOP 8T, MONO and FADE OUT, 27 in all; the screen shows them as a keyboard. Thanks to the viewer who suggested it!
- **A bolder screen.** The lettering is now Terminus Bold, all in capitals: easier to read at arm's length, the layout unchanged. Thanks to the viewer who asked!
- **From Felucca 1.4 / 1.5 (Leo Kuroshita):**
  - **INSERT**, an effect on each track (the drum track too), right after its drive: SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR, with a dry / wet MIX (FX → INSERT, INSERT 2). Its values can be locked on a step.
  - **LFO 2**: the LFO **synced** to the tempo (4 bars to 1/32, triplets), **TRIG** NOTE / FREE, **POL** bipolar / unipolar.
  - **ENV SYNC**: ATK, DEC and REL as note values of the tempo (ENV DEST → ESYNC).
  - **ANALOG filter TYPE**: low-pass, band-pass or high-pass (EDIT → FILTER, on ANALOG tracks).
  - **Note LEN and step velocity**: on the STEP page, KNOB 3 on a note sets how many steps it lasts; SEQ + a synth step + KNOB 2 sets its velocity (1–127).
  - **MIDI LEARN**: GLO + F#3, turn a knob of SLOOP, move a knob of your controller — done. Up to 16 CCs, kept through power-off; HOME menu → SYSTEM → MIDI LEARN CLEAR forgets them.
  - **Fixed** (#191): a latched arp now follows TRN, ROOT, SCALE and KEYS changed after its keys were pressed.
- **TEXTURE, a bed under the mix.** GLO → TEXTURE: a looping VINYL, TAPE, RAIN, WIND, RADIO or ROOM texture, or one of your sample slots, with its level, tone and a slow breath over 1 to 16 bars (MOVE, RATE); it plays with the transport or always, and can pump with the kick. Saved with the project, one per song section. Thanks to the viewer who suggested it!
- **Drum mutes, live** (after Felucca 1.4.1). EDIT + a black key on the drum track: the white keys now mute and unmute their sounds in the sequencer (nothing erased); a black key again goes back to erasing (2.7: the mode stays when EDIT is let go; in 2.6, letting go of EDIT went back to erasing).
- **Each track on its own MIDI channel, every MIDI setting in one place.** GLO → **MIDI**: CH1, CH2, CH3, CH4 (the drums), OFF or 1–16, in and out; GLO → **MIDI 2**: IN, OTHER (what the channels no track has do: SEL the selected track, as before; OFF ignored), OUT, BEND. An external sequencer drives drums on 10, bass on 2, pad on 11 and lead on 8. Two tracks never share a channel (the knob skips the taken ones and says whose they are); OFF is off in and out; changing a channel ends the notes still on. Settings of the FM-1 (the drum channel too, from now: a project no longer changes it). IN and OUT are still on GLO → SYSTEM, CH4 on GLO → DRUMS. Thanks to the viewer who asked!
- **Sustain pedal and pitch bend.** CC 64 holds the notes you let go while it is down (recorded as you hear them); pitch bend bends the track the channel plays by up to BEND semitones (GLO → MIDI 2, 1–12). Thanks to the viewer who asked!
- **Step entry from a MIDI keyboard.** On the STEP page (SEQ tapped), the notes your keyboard plays on the selected track now write the cursor's step, as the FM-1's keys do (a chord: the notes held together; let go: the next step). Its channel must be the selected track's (GLO → MIDI); if it plays another track, the screen says *MIDI PLAYS TRACK n*. SEQ + an empty step also takes the last note or chord played on the keyboard. And when you record (REC armed or recording) with a keyboard that plays another track than the one recording, the screen says *MIDI PLAYS TRACK n* once, so a take that stays empty is explained. Thanks to the viewers who reported it!
- **From Felucca 1.5.1:** **Program Change** loads a track's sound from a keyboard or a sequencer (the n-th sound of the PRESETS list; kit n on the drum channel; after @renebohne's PR #179), the delay's TIME gets **1/4D**, and **REV THROW / ECHO THROW**: hold FX + OCT− (reverb) or OCT+ (echo) and every send goes full while held, the song's settings untouched.
- **Erase a saved loop.** SAVE → PROJECT, KNOB 2 **ERASE** (GO, the song stopped) empties the project slot KNOB 1 picks, that is song section A–D: its section key goes dark, and the song's steps that played it are taken out. Your working loop is not touched. Thanks to the viewer who asked!
- **The web editor offline.** *Download the editor* (under Connect, or on the installer page) saves it as one file: double-click it, it runs in Chrome or Edge without internet. Or *Install the app* (Android too): opened once online, the editor and the installer then work without internet.
- **MIDI IN on one channel.** GLO → MIDI 2 (or SYSTEM) → IN = CH 1 … CH 16: SLOOP answers that channel only, on the selected track (for a sequencer whose other channels drive other gear).
- **No more clicks** when you load a sound (factory or user preset) over notes that are still sounding: they now fade out with their own sound. And none when the track FILTER, the drum track's filter (FX + KNOB 4) or the master FILT start to close (their low-pass used to start from silence under the sound: a crack). Thanks to the users who reported crackles!
- **A cleaner output, in headphones too.** The master limiter now looks 0.7 ms ahead: a hot kick or bass is already turned down when it arrives, instead of its first samples going through the output's soft clipper (a crackle on the beats with MASTER turned up, clearest in headphones). Below the limiter nothing changes; the output is 0.7 ms later. A held loud bass keeps one gain (the limiter waits 35 ms before letting go), so it does not buzz or whistle. And the kicks of the synthesised kits (808, 909…) no longer whistle under their tail: their level glided in steps that jumped a little at every audio block (0.7 ms), a faint high tone (in 2.5 too). Thanks to the user who heard it! Punch-in **FREEZE** now holds the sound at the level the mix had (a big reverb jumped up to +11 dB and could distort), and a sound loaded over held notes fades over 5.8 ms (2.9 before: no thump on a bass).
- **MIDI fixes.** The sustain pedal and the pitch wheel let go of the track they held, even after another track was selected; a project or NEW puts the wheels back to the middle; changing a channel in GLO → MIDI with a note held no longer leaves it stuck; with OTHER = OFF, a note-off on an ignored channel no longer cuts a note; MIDI LEARN says *CC NOT LEARNABLE* for the mod wheel, the pedal and the like.
- **Safer backups.** Restoring a 2.6 backup into an older SLOOP stops before writing anything (it used to stop halfway); a 2.6 backup restores the MIDI settings too, even at their defaults. Updating from 2.5 keeps your drum channel (GLO → MIDI → CH4).
- **Fixed in the web editor:** a value set on one track, then the same value on another (DIV 1/8 on the drums, then 1/8 on track 1), was never sent the second time: the track kept its old value and the editor went back to it. The same for a value set again after a knob moved it on the FM-1. Thanks to the user who tracked it down!
- **The installer finds an FM-1 running CLIPPER** (or another firmware with its own name for the USB port): going from CLIPPER to SLOOP no longer stops at *FM-1 not found*; when the FM-1 really is not there, the message lists the MIDI ports it saw. Nothing changes for the official firmware, Felucca or older SLOOP versions: they are found exactly as before.

Projects, autosaves and backups from 2.5 load as they are (the new parameters start off). Going back to 2.5: a project or the autosave saved in 2.6 (project format 6) does not open there, so keep a backup made before updating; and first put GLO → MIDI and MIDI 2 back to their defaults and clear MIDI LEARN (HOME menu → SYSTEM → MIDI LEARN CLEAR), or 2.5 shows your SYN kits as their defaults.

### New in 2.5

- **PHYS: physical models.** An eleventh engine, from Felucca 1.0 (the models of DaisySP and Mutable Instruments Rings, by Emilie Gillet): plucked and struck strings, bars and bells, drum heads, and strings with sympathetic strings that ring along. Guitars (NYLON GTR, STEEL GTR, MUTED GTR), PLUCK BASS, KOTO, BANJO, SITAR and TANPURA, PHYS HARP, CHIMES, BIG BELL, VIBRA BAR, STEEL PAN, WOOD BLOCK, CELLO BOW, GLASS BOWL, TABLA, CONGA, TIMPANI and more: 26 sounds.
- **NOISE.** A twelfth engine, from Felucca 1.0: noise from analogue to digital, through a resonant filter. WIND, RAIN, OCEAN, VINYL, HISS, RISER, NZ SNARE, BITCRUSH, RADIO, NZ ARCADE, NZ METAL.
- **153 factory sounds** (76 in 2.4): 77 new, every one level-matched. Besides PHYS and NOISE: bass guitar, mono and saw basses, harp, steel drum, glockenspiel, celesta, xylophone, tubular bell, pan flute, harmonica, accordion, a 70s string machine (ENSEMBLE), an 80s poly synth, rock and chapel organs, granular clouds (STR CLOUD, SHIMMER, DRONE, PNO FREEZE, HORN CLOUD), chip sounds (NES BASS, CHIP CHORD, WAVE LEAD…), CZ lead / pad / reso, ROBOT and VOX PAD. See [The sound bank](#the-sound-bank).
- **Two engines, no memory more.** GRAIN, FM6 and PHYS keep their big per-track state in one shared area (a track plays one engine at a time), so the new engines cost no memory at all; the pitch table now takes 768 bytes instead of 8 KB. Every sound of 2.4 renders bit for bit as before.
- **The web editor: piano roll, MIDI files, song.** On the **Sequencer** page: a **length** control (1–64 steps; the steps redraw at once), a **piano roll** to draw, delete and stretch notes and chords with the mouse, and **Export MIDI / Import MIDI** for the selected track (the drum track too, as GM drum notes), with a preview that says what moves or does not fit before anything is written. A new **Song** page edits the order of the sections A–D, as the FM-1's SONG screen does. Thanks to the viewer who suggested them!
- **USB audio at 48 kHz too: record into your phone.** The FM-1's USB audio input now also runs at 48 kHz when the phone, tablet or app asks for it (many only take 48 kHz), resampled in the FM-1 (after Felucca 1.1.5). Plug it into your phone and record into a sampler app. At 44.1 kHz nothing changed.
- **Drum synth: make your own drum kits.** A new page in the web editor changes every value of the synthesised drum sounds — the tone and its pitch drop, the click, the noise (white, the 808's metal, chip, clap), the filter, drive and level — and the FM-1 plays each change at once. Four kits of your own, **SYN1–SYN4**, after the others on the drum track's KIT, stored on the FM-1, in backups and as files.
- **DX7 cartridges in one go.** Drop a .syx file on the editor's FM6 panel, tick up to 27 of its voices (the first 27 are ticked) and **Store cartridge in bank** puts them in B1, B2… in one write, asking before it replaces anything. Choose to add them to the user presets too, and the FM-1's PRESETS and SELECT find them by name; or pick them with PTCH. Thanks to the viewer who asked!
- **A delay send for the drums.** GLO → DRUMS → **DLY** (next to REV) sends the drum track into the tempo delay: echoing hats, dub snares. CC 94 on the drum channel sets it too. Thanks to the viewer who asked!
- **MIDI CCs (after Felucca 1.1.5).** A controller's knobs now set the sound: CC 7 level, 10 pan, 74 the track's filter, 71 resonance, 73 / 75 / 72 attack / decay / release, 5 glide, 91 / 93 / 94 the reverb, chorus and delay sends, on the track the channel plays (as the notes). Until now SLOOP ignored every CC.
- **Swing reads 0 to 100.** 0 is straight, 100 the strongest (a step pair played 75 / 25, MPC's 75 %); it used to read 50–75 %. The swing itself and your projects did not change.
- **SEL, as printed on the button.** The key / scale button between FX and ENV is now called SEL everywhere (its pages SEL and SEL 2, the calibration, the guides); it was written SCL. Not to be mixed up with the SELECT knob.
- **The DRUMS page's level dial** goes from ghost on the left to hard on the right (its needle followed the wrong order; the levels were right).
- **Fixed** (2.4.1, folded into 2.5): imported DX7 patches with **AMS** above 0 (about one in four) played noise and static: they now sound as on a DX7. The **click** (and the REC count-in) is heard again with your own drum kits and with the drum track muted or another track soloed: it has its own sound now. In chord mode, a key on the **STEP** page writes the whole chord it plays, not only its root.

Projects, autosaves and backups from 2.4 load as they are. Going back to 2.4: a track playing PHYS or NOISE opens with another engine there, and 2.4 does not keep the SYN kits (a drum track on SYN1–4 plays USR3+4 there), so keep a backup.

### New in 2.4

- **FM6: six-operator FM, DX7 patches.** A tenth engine: the classic six-operator FM synthesis of Dexed (msfa), as Felucca 1.0 ported it — 32 algorithms, a full patch per track. Eight factory patches (TINE EP, GLASS BELL, ROUND BASS, BRASS SECT, SOFT PAD, WOOD BARS, DRAWBARS, NYLON PICK) in the sound bank, a bank of 27 of your own on the FM-1, and in the web editor a patch editor that **imports DX7 SysEx** (one voice or a 32-voice bank) and exports it. DIGITAL (the 4-operator FM) stays as it was. See [FM6](#fm6-six-operator-fm-and-dx7-patches).
- **Parameter locks.** A step held: **PRESETS** gives one sound parameter another value for that step only, **ALGORITHM** picks which one (the last one you turned). 24 locks per track, several on one step. See [SEQ — steps](#seq--steps-step-sequencer).
- **Micro timing.** A step held: **KNOB 4 NUDGE** moves it off the grid, half a step early to half a step late, in 1/64 of a step.
- **Fills.** A step held: **OCT+** makes it *fill only* or *no fill*. Hold **GLO** + key **9** for a fill while you hold it, or key **10** for a fill on the whole next bar.
- **Quick chain.** Hold **SAVE** and tap several sections (A B B C…): let go and they play in turn, each for its pattern's length, round and round. See [Song mode](#song-mode).
- **Clock only.** GLO → MIDI 2 → **IN** = **CLOCK**: SLOOP follows the MIDI clock and ignores incoming notes (asked for by the community).
- **The sequencer to MIDI OUT.** GLO → MIDI 2 (or SYSTEM) → **OUT** = **SEQ**: what the sequencer, the arp and the rolls play goes out on USB MIDI too (each track on its channel, the drums on 10) — drive another synth or record the notes in a DAW. **KEYS** (as before): only what you play on the keys.
- **Longer steps, dotted delays.** DIV goes to **1/2**, **1BAR** and **2BAR** (a 64-step track can last 128 bars: drones, chord changes, slow songs). The delay's TIME has **1/8D** and **1/16D**, the dotted delays.
- **A filter on each track.** One knob, **FILT**: turn left for a low-pass, right for a high-pass, centre for off — on each synth track and on the drums. It is on the new **FILTER** page (FX, then SELECT or FX again), and live under **FX held + KNOB 4** for the selected track. It can be locked on a step, it stays when you change the sound, and it is saved with the project (asked for by the community).
- **CHORD+ (after HiChord and minichord).** In chord mode the black keys change the chord you play: major ↔ minor, 7th, sus4, 9th, inversion, even while it is held. **STRUM** plays a chord's notes one after the other, **VLEAD** voices each chord nearest the last. See [SEL — key and chords](#scl--key-and-chords).
- **Your own drum kits, and a 4th sample slot.** A new slot, **USR4**, in flash nothing used before. The drum track's KIT goes on to **USR1–USR4** and **USR3+4**: a big kit of about 15 s over two slots, so USR1 and USR2 stay free for instruments. Build it in the editor's new **Drum kit** page (drop WAVs on 16 pads, pitch, gain and length each, choose where it goes) and send it. See [Your own drum kits](#your-own-drum-kits-kit-usr1usr4-usr34).
- **A new web editor.** Rebuilt to look and feel like the FM-1: its black screen, the four track colours, its own pixel font; the pages of each button as rows of four coloured knobs, values you drag like a knob, the steps as the device's tiles. See [The web editor](#the-web-editor).
- **The visualiser.** On the TRACKS screen, tap **HOME**: twelve full-screen visualisers of what plays (oscilloscope, spectrum, spectrogram, Lissajous, VU meters, circle, tape, LCD, bounce, orbit, wires and the SLOOP logo itself), **SELECT** to change. See [The visualiser](#the-visualiser).
- **The menu in sections.** HOME held: SCREEN, LIGHTS, AUDIO, SYSTEM; **SELECT** turns the sections as it turns the pages, and KNOB 1, 2, 3 set the rows of the section directly, values in large type.
- **Bigger values.** The pages without a graph (EDIT, VOICE, ENV DEST, LFO DEST, GLOBAL, MASTER, SYSTEM, FILTER…) use the empty middle of the screen: their four values in large type, placed as the knobs are (1 2 / 3 4), the one you turn in white (asked for by the community).
- **SELECT turns the pages.** On a page (ENV, LFO, FX, EDIT, ARP, SEQ, SEL, GLO, SAVE), **SELECT** goes to the previous / next page of that group: no need to press LFO again to reach LFO DEST. On HOME, and while a layer is held, SELECT is still the tempo (asked for by the community).
- **Drums with the keys, heard as you pick.** On the drum **grid** page the white keys are the 16 steps of the sound KNOB 1 picks: press to set a step (you hear it), again to clear it; the first four black keys pick the page of steps. Picking a drum sound with KNOB 1 (grid page, or the SEQ layer on the drum track) plays it, and moving to a step with KNOB 2 on the grid plays what it holds (asked for by the community).
- **Lights.** HOME → **KEYS** has **ALL KEYS**: every key glows. With **NOTES** on, the short notes of the sequencer now light their keys too (each note stays lit about a tenth of a second, as the drum hits do: before, a 1/16 note could end between two screen frames and never show).
- **Fixes.** A MIDI START from a DAW during the REC count-in now starts and records at once (it left SLOOP armed and silent). Swing no longer shuffles the triplet divisions (8T, 16T), where it played a different note late on every beat. Turning DIV or the arp's RATE in the first beat after PLAY no longer skips a step. In the SEQ layer, KNOB 2 (DIV) now reaches 1/2, 1BAR and 2BAR too. The editor no longer writes presets or a preset bank to flash while the song plays (a ~50 ms drop-out): it asks you to stop first, as the FM-1 does. Values of 10 kHz and up show their unit (*12 kHz*, not *12.0 kH*). After Felucca 1.0.2 – 1.0.3.1: a knob turned as you let go of a layer (FX, EDIT, SEL, GLO…), or while you press PLAY in one, no longer edits the page under it; the processor's divide-by-zero trap is off (a compiler quirk could crash the FM-1 into UBOOT on a divide its code guards against); the serial console is off unless you turn it on (HOME menu → **USB SERIAL**), so macOS 13–15 see the USB audio input; the editor's **Import SysEx** reads damaged files (cut short, several banks, a wrong checksum) and says why when a file has no DX7 voice.
- Projects are now saved in format **FUN5** (the locks, nudges and fill conditions); projects, autosaves and backups from 2.3 load as they are. A backup from 2.4 also holds the FM6 bank. Going back to 2.3: it cannot read FUN5 projects (they look empty, and its autosave can write over the music in progress), and a 2.4 backup restores into 2.4 only — save a backup first.

### New in 2.3

- **A MIDI keyboard on the MIDI IN jack.** The FM-1's 3.5 mm TRS MIDI input works: channels 1–3 play the synth tracks, 10 the drums, 4–16 the selected track. The input reads its buffer by content, so no note is left hanging (fix from Felucca [Salt], by ChanceTheMaker and keremimo). See [MIDI keyboards](#midi-keyboards).
- **MIDI clock in.** GLO → SYSTEM → **SYNC**: USB or TRS, a setting of the FM-1 that stays when you load a project. SLOOP follows the master's tempo, START, CONTINUE and STOP, pulse by pulse, so it never drifts (after Felucca 1.0, from contributions by ChanceTheMaker and keremimo). See [MIDI keyboards](#midi-keyboards).
- **USB audio: record the FM-1 on a computer.** On USB the FM-1 is also an audio input (*Felucca*, 44.1 kHz stereo, no driver): record its master output in your DAW or Audacity, MIDI and the editor still working on the same cable (after Felucca 1.0). HOME menu → **USB AUDIO**: the level follows the MASTER knob, or **FULL**, a fixed full level. See [USB audio](#usb-audio-record-on-a-computer).
- **Choose how REC records.** On the REC screen: KNOB 1 **mode** — *free* (the free take: the tempo follows you) or *tempo* (record at the tempo you set) — KNOB 2 the **length** (1, 2 or 4 bars), KNOB 3 the **start** — your first note, or a one-bar **count-in** after PLAY. See [Recording](#recording).
- **Lights for playing in the dark.** Hold HOME → **LIGHTS**: every button glows (LOW, MID, HIGH), so the labels are readable on a black FM-1; the active ones stay at full light. **KEYS**: the C keys, or every white key, glow too. **NOTES**: the notes playing light their keys, on every page and in every layer (by @renebohne). The glow is a short pulse on every scan, as in Felucca 1.0.1: no flicker, and the dim marks read as dim. See [Lights](#lights).
- **Backup and restore.** The editor saves everything on the FM-1 in one file — the music you are working on, the projects, the user presets, the samples, the settings — and puts it all back. See [The web editor](#the-web-editor).
- **CHOP: recordings of any length.** A recording longer than a slot (about 7 s) is no longer a dead end: tick the chops you keep, untick the rest, shorten any chop (its length slider, or drag the handle at the bottom of the wave), or press **Fit to slot** to shorten the longest ones just enough. Only the kept chops go to the slot or the WAVs, on consecutive keys. See [The web editor](#the-web-editor).
- **Back to the official firmware from the installer page**, a backup first: select M-VAVE's FM-1 V15 file and install it (as in Felucca 1.0).
- **Steadier.** The knobs answer every click: no more dead moments, double clicks or jumps. A note-off sent from a computer is never dropped any more when a lot of MIDI arrives at once (a hanging note), and a malformed MIDI message is ignored. When the processor is overloaded, SLOOP fades out one voice at a time, after two late halves in a row and never the bass or the lead, instead of cutting the oldest note. Keys play about a millisecond sooner. A key let go just after a change of VOICE (POLY, MONO…) no longer leaves its note stuck. The settings, projects and presets are checked more strictly when they are read back from flash. (All after Felucca 1.0.)
- The installer page shows the right numbers (68 sounds, 37 kits).

### New in 2.2

- **A new drum engine.** Every synthesised drum is now built like on the classic machines: a tuned body with a pitch drop and a hold, a second partial for the drum heads, a click for the attack, noise through a resonant filter, drive. Softer hits are darker as well as quieter. The 32 synthesised kits are rebuilt on it, each with 16 sounds of its own — new: **PHONK** (melodic cowbell), **AMAPIANO** (log drum), **GARAGE**, **D.HOUSE**. Kits 1–5 are now a sampled **ACOUSTIC** kit (CC0 studio recordings) and its treatments. Every kit is level-matched. See [Drum kits](#drum-kits).
- **68 sounds, browsed by kind.** PRESETS goes through basses, keys, organs, pads, leads, plucks and bells, stabs; the kind is shown next to the name. 14 new: 808 SLIDE, ACID 303, PLUGG BASS, SUPERSAW, M1 PIANO, AFRO KEYS, GRAND PNO, KALIMBA, PLUGG BELL, GLASS PAD, SAW PAD, RAVE STAB, DUB CHORD, HOUSE ORGN. Every factory sound is level-matched: the same LEVEL gives the same loudness. See [The sound bank](#the-sound-bank).
- **A real grand piano.** GRAND PNO is a Steinway recorded note by note (CC0); long notes fade as on the real one. DUSTY PNO and LOFI KEYS are the same piano through an old sampler.
- **Lock a layer.** Hold a layer button and tap HOME: the layer stays open with the button let go, both hands free (FX with one hand on the keys and the other on FILTER / DUST / DUCK). Any other button lets it go. See [The panel](#the-panel-tap-hold-layers).
- **Stereo effects.** The chorus is stereo, and the reverb is new: a feedback delay network, dense and wide, with no metallic ring.
- **More reliable.** Saves that fail are retried (*SAVE ERROR: RETRYING*) and everything is saved before an update; the end of a song gives your loop back; swing never plays a step twice; SONG REC counts bars right; a voice retriggered in UNISON, TRIO or PHASE no longer clicks; NEW PROJECT and saving a user preset wait until the song stops; the installer refuses a damaged package before writing it; the button lights no longer flicker.

### New in 2.1

- **Songs, live:** hold SAVE — keys 1–4 play sections A–D on the next bar, keys 5–8 save the loop into them, key 14 records the song as you play it (each section and its bars). See [Song mode](#song-mode).
- **Landmarks on the keys:** while a layer is held, and on the drum track, keys 1, 5, 9 and 13 glow dimly — the first key of each row of the 4 × 4 grid on the screen. What is on (an effect, a step, a sound) stays fully lit.

### New in 2.0

- **Hold a button, touch a key.** Every function button is a *layer*: hold it and the 16 white keys and the four knobs change job, the screen shows how. Tap it and its pages open as before.
- **16 drum sounds on the white keys**, black keys double them. **OCT− / OCT+ held** = ghost / hard hits. Hits keep their level and a **ratchet** (x1–x4) in the pattern.
- **Note repeat** (ARP + key), **erase as it plays** (EDIT + key), **steps under your fingers** (SEQ + key, Elektron style), **one-key chords in the song's key** (SEL), **mute / solo / tap tempo** (GLO).
- **Undo / redo** (EDIT + OCT− / OCT+), **hold REC to clear**, and an **autosave** that brings your beat back at power-on.
- **MPC swing** (50–75 %), a sample-accurate clock (no drift, any tempo), tighter glides for the 808s.
- **Master:** **DUST** (an old sampler and a record: bits, rate, crackle), **DUCK** (the kick pumps the synths), **FILT** (DJ filter: low-pass ← OFF → high-pass).
- **Web editor:** the drum track as a 16-lane grid with levels and ratchets, the kit, the master page.
- **Safer updates:** the installer checks the package's SHA-256 and only resumes SLOOP's own update loader; the loader checks the package CRC before it starts the new firmware, and refuses a flash chip it does not know.

---

## Contents

1. [Install](#install)
2. [Sixty seconds to a beat](#sixty-seconds-to-a-beat)
3. [The colour code](#the-colour-code)
4. [The panel: tap, hold, layers](#the-panel-tap-hold-layers)
5. [The drum track](#the-drum-track)
6. [Recording](#recording)
7. [Layers in detail](#layers-in-detail)
8. [Undo, clear, save, autosave](#undo-clear-save-autosave)
9. [Master: DUST, DUCK, FILT](#master-dust-duck-filt)
10. [Punch-in effects](#punch-in-effects)
11. [Screens](#screens)
12. [The sound bank](#the-sound-bank)
13. [Drum kits](#drum-kits)
14. [Your own samples](#your-own-samples-usr1usr4)
15. [Song mode](#song-mode)
16. [The web editor](#the-web-editor)
17. [Sound design pages](#sound-design-pages)
18. [MIDI keyboards](#midi-keyboards)
19. [USB audio: record on a computer](#usb-audio-record-on-a-computer)
20. [Lights](#lights)
21. [Specifications](#specifications)
22. [Rescue, going back, credits](#rescue-going-back-credits)

---

## Install

1. Double-click **`INSTALL-SLOOP.bat`** in the SLOOP folder. It builds the firmware and opens the installer at `http://localhost:8766/webapp/installer/`.
2. In **Chrome or Edge**, connect the FM-1 to the computer by USB (a data cable, directly — no hub).
3. Press **INSTALL**, allow MIDI access, and wait for *Done*. Keep the black window open until then.

The FM-1 restarts on the SLOOP logo. The editor is at `http://localhost:8766/webapp/editor/` (or **`OPEN-EDITOR.bat`**).

## Sixty seconds to a beat

1. **ALGORITHM** to track **4** (orange, drums). The white keys play 16 sounds: **F3 kick**, G3 kick 2, A3 snare, B3 clap, **C4 hat**, D4 open hat… **PRESETS** picks a kit: try *808* or *BOOMBAP*.
2. Press **REC**: *rec ready*. **Play a beat freely, at your own tempo** — no click, no count-in. Hold **OCT−** while you hit for ghost notes, **OCT+** for hard ones.
3. **Press REC on the "1" after your last bar.** The loop closes: its length sets the tempo, the hits snap to the grid, the loop plays at once.
4. **REC** again while it plays: you record on top (overdub). Hold **ARP** and hold the hat key: a 1/16 hat roll, recorded as ratchets.
5. Turn **ALGORITHM** to track **1** (blue, *808 BOOM*), **REC**, play a bass line. Hold **SEL** and press the key of your song (e.g. D); on track 2 hold SEL and turn **KNOB 1** to *7TH*: every white key is now a chord of the key.
6. Hold **FX** and press a key (white or black) for a punch-in effect; still holding FX, turn **KNOB 2** for DUST, **KNOB 3** for DUCK.
7. Made a mistake? Hold **EDIT** and press **OCT−**: undo.

## The colour code

| Colour | Track | Knob |
| --- | --- | --- |
| **blue** | 1 · synth | KNOB 1 |
| **green** | 2 · synth | KNOB 2 |
| **yellow** | 3 · synth | KNOB 3 |
| **orange** | 4 · drums | KNOB 4 |

The four dials at the bottom of the screen show what KNOB 1–4 do now. White always means *what you are touching*. Red always means *recording*.

## The panel: tap, hold, layers

Every function button has two lives. **Tap** it (press and let go, touching nothing else): its pages open, as on any FM-1 firmware. **Hold** it: a **layer** — the 16 white keys and KNOB 1–4 change job while it is held, and after 0.35 s (or at once when you use a key or knob) the screen shows the 16 keys as tiles and the knobs as dials. Let go: back to playing.

The tiles are four rows of four, keys 1–4, 5–8, 9–12, 13–16. To find them without looking at the screen, the first key of each row (1, 5, 9, 13) glows dimly while a layer is held, and on the drum track; the keys at full light are what is on.

**Lock a layer:** hold its button and tap **HOME** — the layer stays open when you let the button go, both hands free for the keys and the knobs (*LOCK* on the screen, the button blinks). Any other button lets it go (HOME, the layer's own button, ENV…) and does only that; PLAY, REC and OCT− / OCT+ keep working inside it.

| Hold | Keys | KNOB 1 · 2 · 3 · 4 | Tap |
| --- | --- | --- | --- |
| **FX** — *punch* | a punch-in effect while the key is held | FILTER · DUST · DUCK · TRK FILT (the selected track's filter) | FX pages |
| **EDIT** — *erase* | erase that sound / note from the pattern | SHIFT · LENGTH ×2 / ½ · TRANSPOSE · — | EDIT pages (drums: grid / kit) |
| **ARP** — *roll* | note repeat on the grid | RATE · — · — · — | ARP pages |
| **SEQ** — *steps* | steps 1–16 of the page — a step held: OCT+ its fill condition (normal · fill only · no fill), OCT− clears its nudge, locks and condition | SOUND / NOTE · DIV · SWING · LENGTH — a step held: SOUND / NOTE · LEVEL · RATCHET · NUDGE (PRESETS: the lock, ALGORITHM: its parameter) | SEQ pages (drums: grid / kit) |
| **SEL** — *key* (between FX and ENV; not the SELECT knob) | the key of the song | CHORD · SCALE · KEYS · TRANSPOSE | SEL pages |
| **GLO** — *mix* | 1–4 mute · 5–8 solo · 9 **fill** while held · 10 **fill bar** (the next bar) · 16 tap tempo | level of tracks 1 · 2 · 3 · 4 | GLO pages |
| **SAVE** — *song* | 1–4 play section A–D (next bar; two or more tapped while SAVE stays held: a **chain** of them, looped) · 5–8 save the loop into A–D · 13 loop / song · 14 SONG REC · 16 the song screen | — | TRACKS: the SONG screen · else the SAVE pages |

Other controls:

| Control | Action |
| --- | --- |
| **PLAY** | start / stop all four tracks (works inside any layer) |
| **REC** | playing: record now / stop · stopped: arm (the first note starts) · free take: close the loop |
| hold **REC** | clear the selected track (a ring fills: keep holding ~2 s; let go before and nothing happens) |
| **SAVE** | on TRACKS: the SONG screen · elsewhere: the SAVE pages |
| **EDIT + OCT− / OCT+** | undo / redo |
| **ALGORITHM** | select the track (on every page) |
| **PRESETS** | the selected track's sound, or the drum kit |
| **SELECT** | on HOME (and inside a layer): the tempo · on a page: the previous / next page of its group (it stops at the ends) · on the DRUMS screen: grid / kit |
| **OCT− / OCT+** | synth tracks: octave (both: back to 0) · drum track, held: ghost / hard hits |
| **HOME** | the TRACKS screen · on the TRACKS screen: the [visualiser](#the-visualiser) (HOME again closes it) · hold: the menu (SCREEN, LIGHTS, AUDIO, SYSTEM) · tapped while a layer is held: lock it open |
| **ENV / LFO** | their pages |

## The drum track

Track 4 plays **16 sounds, one per white key** from the lowest F to the highest G; a black key plays the sound of the white key on its left (two fingers on one sound, for fast rolls).

| Key | Sound | Key | Sound | Key | Sound | Key | Sound |
| --- | --- | --- | --- | --- | --- | --- | --- |
| F3 | kick | C4 | hat | G4 | snare 2 | D5 | ride |
| G3 | kick 2 | D4 | open hat | A4 | low tom | E5 | shaker |
| A3 | snare | E4 | pedal hat | B4 | hi tom | F5 | conga |
| B3 | clap | F4 | rim | C5 | crash | G5 | cowbell |

**Levels:** every hit has one of four levels — **GHOST**, **SOFT**, **NORM** (as played), **HARD**. Hold **OCT−** while you hit for ghost notes, **OCT+** for hard hits; they are recorded so. **Ratchets:** a hit can repeat x1–x4 inside its step (ARP rolls record them; SEQ + a step + KNOB 3 sets them). The closed and pedal hats choke the open one.

## Recording

SLOOP records live and layers every pass on top of the last (overdub). Notes go to the nearest step **as you heard it**: the time between a key and its sound (~12 ms) is taken back, so what you play on the beat lands on the beat. Chords are kept on the synth tracks (up to 4 notes a step); held notes become ties.

| When | REC does | Then |
| --- | --- | --- |
| **Playing** | records the selected track **at once** | REC again stops recording, the loop plays on |
| **Stopped, project with notes** | arms (*rec ready*, the REC light blinks) | **your first note starts the loop and is step 1**; PLAY starts it too |
| **Stopped, empty project** | arms (*rec ready* · *play freely*) | a **free take** (see below), or MODE *tempo*: as with notes |

**The REC screen sets how it records** (armed, before the first note), with the knobs:

| Knob | Dial | Choices |
| --- | --- | --- |
| KNOB 1 | **mode** (empty project only) | **free**: a free take, the tempo follows you · **tempo**: record at the tempo set (SELECT) |
| KNOB 2 | **length** | the loop of the selected track: **1, 2 or 4 bars** |
| KNOB 3 | **start** | **note**: your first note starts the loop · **count**: press **PLAY**, one bar of clicks (4, 3, 2, 1 on the screen), then the loop starts recording; notes played before only sound |

MODE and START are settings of the FM-1: they stay as you left them. In a project with notes there is no MODE: it always records at the tempo set (a free take would change the tempo of what is already there). During the count-in, REC cancels it and PLAY goes back to *rec ready*.

**Free take — the loop follows you.** On an empty project there is no tempo yet, so you set it by playing:

1. REC, then play freely. The screen shows *free take*, the seconds, and the loop it would make right now (*2 bars · 92 bpm*).
2. **Press REC on the "1" after your last bar.** The time from your first note to that press is the loop: SLOOP picks 1, 2 or 4 bars at the tempo nearest the one set (within 3 % the set tempo is kept), writes your notes into it with their lengths and levels, and plays it at once. All four tracks take that length.
3. **PLAY** during a free take drops it. A take closes by itself after 24 s.

- While recording the REC light is solid and the track shows a red *rec*. Turn ALGORITHM and the take moves to the next track without stopping.
- The **PLAY light flashes on every beat**: a visual metronome. An audible click: GLO → GLOBAL → **CLICK** (`OFF`, `REC`, `ON`); it is never recorded.
- **Swing** goes from 0 (straight) to 100 (the strongest, MPC swing at 75 %) (GLO → GLOBAL → SWING for all tracks, SEQ + KNOB 3 per track). The swing of a track adds to the global one.

## Layers in detail

### FX — punch

The 16 white keys and the 11 black keys are the [punch-in effects](#punch-in-effects); they run while the key is held. The knobs drive the [master](#master-dust-duck-filt): **KNOB 1 FILTER** (turn left: low-pass, right: high-pass, centre: off), **KNOB 2 DUST**, **KNOB 3 DUCK**; **KNOB 4 TRK FILT** is the same filter on the selected track only (its FILT, on the FX → FILTER page). Keys pressed while FX is held never play or record notes.

### EDIT — erase

Hold EDIT and press a key: that sound (drums) or that note (synths; with CHORD on, the notes of its chord) leaves the selected track's pattern — **while playing**, from every step the playhead passes while you hold the key (MPC style: hold the hat key for one bar and the hats of that bar are gone); **stopped**, from the whole pattern at once. *ERASED* flashes. The knobs reshape the whole pattern:

- **KNOB 1 SHIFT** — every step one later / earlier (turns the groove around).
- **KNOB 2 LENGTH** — right: ×2 (the pattern copied after itself, up to 64 steps); left: ½.
- **KNOB 3 TRANSPOSE** — every note a semitone up / down (synth tracks).
- **OCT− undo · OCT+ redo** (the knob turns of one hold count as one change).
- **A black key** (drum track, 2.6): **MUTE mode** — the white keys now mute / unmute their sound in the sequencer, live, nothing erased (a muted sound shows *OFF* in red). A black key again goes back to erasing (2.7: MUTE mode stays when you let go of EDIT). The mutes stay until you unmute; a project loaded starts with every sound playing.

### ARP — roll (note repeat)

Hold ARP and hold a key: it repeats on the grid at the **RATE** of KNOB 1 — 1/8, 1/16, 1/32, 32T, 1/64 — locked to the tempo and the swing, so it always lands in time. On the drum track OCT− / OCT+ make it ghost / hard. While recording, a roll is written as ratchets (a 1/32 roll on a 1/16 track: x2 on each step). Rolls end with their key.

### SEQ — steps (step sequencer)

The 16 white keys are the 16 steps of the page; the lit ones play. The first four black keys (F#3, G#3, A#3, C#4) or **OCT− / OCT+** pick page 1–4 (steps 1–16, 17–32, 33–48, 49–64, up to the track's LENGTH).

- **An empty step:** press its key — it is set at once. Drums: with the sound shown (KNOB 1 picks it, or the last pad you hit); synths: with the note or chord you played last (on the keys, or a MIDI keyboard from 2.6).
- **A set step:** press and let go — it is cleared (with its nudge, locks and fill condition). Hold it and turn a knob instead — it is edited, and kept: **KNOB 1** sound (drums) / note (synths), **KNOB 2 LEVEL** (ghost, soft, norm, hard; on a synth step, 2.6: **VEL**, its velocity 1–127), **KNOB 3 RATCHET** (x1–x4), **KNOB 4 NUDGE**; **PRESETS** a parameter lock, **ALGORITHM** which parameter; **OCT+** its fill condition. Hold several step keys to edit them together. **OCT−** with a step held clears its nudge, locks and condition.
- **No step held:** KNOB 1 the sound / note to set · KNOB 2 **DIV** (1/4 … 1/32, triplets, 1/2, a bar, two bars) · KNOB 3 **SWING** of the track · KNOB 4 **LENGTH** (1–64 steps; each track loops on its own length, polymeters stay in phase).

**Nudge (micro timing).** A step held + KNOB 4 moves it off the grid: −32 … +31 in 1/64 of a step, minus = early (the step plays before its grid time, inside the previous step), plus = late. The ratchets of the step move with it; the recording and the swing stay on the grid. On the drum track the whole step moves, every sound. A nudged step shows a dot in the corner of its tile.

**Parameter locks.** A step held + **PRESETS** gives one sound parameter another value *for that step only* — the **lock parameter** starts as the last sound knob you turned on a page (ENV, LFO, FX, EDIT, VOICE…; *FLT* of ENV DEST until you turn one) and **ALGORITHM** steps through the others (wrapping round); the title line shows it: *lock dst 14*, *lock flt --* (no lock yet). The first click of PRESETS makes the lock at the track's current value, the next ones move it; at the next step without a lock on it the parameter comes back to what it was (notes still ringing follow, Elektron style). A knob turned on the page while a lock is in force wins: that value is kept as the new base. Several locks can sit on one step (one per parameter), 24 per track; the pattern, arp, key and voice-mode parameters cannot lock. A locked step shows the same dot as a nudged one; OCT− with the step held clears both (undo, EDIT + OCT−, is for the steps: it does not bring nudges and locks back). Locks and nudges are saved with the project and shown in the web editor (Sequencer tab, step detail).

**Fill conditions.** A step held + **OCT+** cycles its condition: *normal* → **FILL ONLY** (plays only during a fill) → **NO FILL** (silent during a fill) → normal. A fill is what you call while you play: hold **GLO** and hold white key **9** (*fill*) — the fill lasts as long as the key — or press key **10** (*bar*): the whole next bar plays as a fill, then it is over (press again before the bar to cancel). Build a beat whose rolls, crashes and pickup notes are FILL ONLY and whose main hat is NO FILL, and one finger brings the fill in and out on the bar. A skipped step is silent whole — no note, no MIDI, no ratchet, and no lock of its own (the sound goes back to its base, as at any step without a lock); the pattern runs on. On the drum track the condition is the step's, every sound in it. The tile of a FILL ONLY step carries a small **F** in its top left corner, a NO FILL step an **×** (the nudge / lock dot stays top right); the GLO tiles *fill* and *bar* light while they act. OCT− with the step held resets the condition with the nudge and locks; STOP ends any fill. Conditions are saved with the project and shown in the web editor (the step detail's *Fill* select, F / × on the grid). The arp and the rolls never mind a fill.

### SEL — key and chords

- **Any key** sets the **key of the song**: the root of all three synth tracks (*KEY D*).
- **KNOB 1 CHORD** (selected synth track): OFF, TRIAD, 7TH, 9TH (1-3-7-9, the lo-fi / R&B voicing), SUS4, POWER. With a chord on, **the white keys walk the scale from C4** — C4 is the chord of the key's I, D4 the II, E4 the III… — and one finger plays the whole chord, recorded as a chord. With SCALE on CHR, the chords come from the minor scale.
- **CHORD+ (2.4, after HiChord and minichord): the black keys change the chord.** With a chord mode on, hold a black key while you play a white one — or press it while the chord is held, and the chord changes under your finger: **F#** major ↔ minor, **G#** adds the 7th, **A#** sus4, **C#** adds the 9th, **D#** an inversion (both octaves of black keys; hold several to combine them; the 7th and 9th come from the scale: in C major, G4 (the V chord, G) with G# is G7, with F# + G# Gm7). What you play is recorded as it sounds. On the **SEL 2** page: **STRUM** spreads a chord's notes like a strummed guitar (1–60 ms a note; right: low to high, left: high to low), on the keys and on the chord steps the sequencer plays; **VLEAD** ON voices each chord nearest the last one, so a progression moves smoothly instead of jumping.
- **KNOB 2 SCALE** for all synth tracks (16 scales: major, minor, dorian, mixolydian, pentatonics, harmonic, blues…).
- **KNOB 3 KEYS**: OFF (all keys chromatic), SNAP (every key rounded to the scale), WHITE (the white keys walk the scale, the black keys are silent).
- **KNOB 4 TRANSPOSE** the selected track, ±24 semitones.

Changing a sound (PRESETS, a user preset) never changes the key, the chord mode, the pattern or the mix of its track.

### GLO — mix

- White keys **1–4 mute** tracks 1–4 (a muted track fades out in a few ms and plays no new notes; its pattern runs on in time), keys **5–8 solo** them (several solos add up). The tiles show what is heard.
- The last white key (**G5**): **tap tempo** (two taps or more).
- The first black key (**F#3**, 2.6): **MIDI LEARN** on / off (see [MIDI keyboards](#midi-keyboards)).
- **KNOB 1–4: the levels** of tracks 1–4.

## Undo, clear, save, autosave

- **Undo / redo:** hold EDIT, press OCT− / OCT+. One level: the last recording pass, erase, clear, step or pattern edit; redo takes it back again.
- **Clear a track:** hold REC. After 0.7 s the press is cancelled and a ring fills; keep holding ~1.3 s more and the selected track is cleared (*TRACK 2 CLEARED*). Let go before: nothing. Undo brings it back.
- **Save:** SAVE + keys 5–8 save the loop into section / project A–D (= SLOT 1–4); SAVE → PROJECT has SLOT, LOAD, SAVE too.
- **Autosave:** when the transport is stopped and you have not touched anything for 2.5 s (at most every 20 s), the working project is kept in flash; at power-on SLOOP comes back exactly as you left it.
- **New project:** SAVE → TOOLS → NEW (turn to GO): the four tracks back to their power-on sounds, empty patterns (undoable).

## Master: DUST, DUCK, FILT (and TEXTURE)

**TEXTURE (2.6, GLO → TEXTURE, TEXTURE 2):** a looping bed under the mix without taking a track: **SRC** VINYL, TAPE, RAIN, WIND, RADIO, ROOM or a sample slot (USR1–4, looped), **LEVEL**, **TONE** (low-pass ← off → high-pass), **MOVE** (it breathes, level and brightness) over **RATE** (1–16 bars), **WHEN** (PLAY: with the transport / ALWAYS), **DUCK** (the kick pumps it). Saved with the project and each song section.


On the whole mix, after the tracks' sends (FX + KNOB 1–3, or GLO → MASTER):

- **DUST** 0–100 %: the mix through an old sampler and a record — drive into a soft clip, a lower sample rate (down to ~11 kHz), fewer bits (down to 8), a low-pass closing to ~3 kHz, and while the transport plays a little hiss and crackle (a stopped SLOOP is silent).
- **DUCK** 0–100 %: every kick pumps the synth tracks down and back over an 1/8 note — the sidechain sound, in time at any tempo.
- **FILT**: a DJ filter. Left of centre a low-pass closing, right a high-pass opening, centre OFF. It glides (no zipper noise).
- **ROLL** (GLO → MASTER): the note-repeat rate of ARP + key.

## Punch-in effects

Hold **FX**, then hold a key — the 16 white keys from the lowest F to the highest G, and (2.6) the 11 black keys. The effect runs on the whole mix while the key is held and lets go cleanly when you release it. Loops and the gate are locked to the tempo and start on the grid.

| Key | Effect | Key | Effect |
| --- | --- | --- | --- |
| 1 | loop 1/4 | 9 | low-pass sweep |
| 2 | loop 1/8 | 10 | high-pass sweep |
| 3 | loop 1/16 | 11 | phone |
| 4 | loop 1/32 | 12 | bit crush |
| 5 | stutter (1/16 triplets) | 13 | alias (sample-rate drop) |
| 6 | reverse | 14 | gate 1/16 |
| 7 | tape stop | 15 | echo (dotted 1/8) |
| 8 | half speed | 16 | tape wobble |

The black keys (2.6), from the lowest F# to the highest:

| Key | Effect | Key | Effect |
| --- | --- | --- | --- |
| F#3 | **KILL LOW**: the lows gone (below ~250 Hz, 24 dB/oct, DJ style) | F#4 | **FLANGER**: a jet sweep over a bar, left and right apart |
| G#3 | **KILL MID**: the mids gone (~250 Hz – 2.5 kHz) | G#4 | **AUTO-PAN**: the mix in mono, left and right once a beat |
| A#3 | **KILL HIGH**: the highs gone (above ~2.5 kHz) | A#4 | **FREEZE**: the mix poured into the reverb and held there for as long as you hold the key; let go and it dies away with the reverb's SIZE |
| C#4 | **REWIND**: the record pulled back: it slows, stops and spins backwards faster and faster (about a third of a second of the past), then silence until you let go | C#5 | **LOOP 8T**: loop 1/8 triplet |
| D#4 | **OCT UP**: the mix an octave up | D#5 | **MONO**: left and right in one |
| | | F#5 | **FADE OUT**: the mix fades to nothing over two beats |

The screen shows the 27 keys as a keyboard: the white keys in four rows of four, as on the other layers, the black keys above them, each between the two white keys it sits between on the FM-1 (the one after a row's last white key at the right end of that row). The effect held is lit white.

## Screens

- **TRACKS** (HOME) — the performance view: tempo, swing, transport, bar.beat; each track with its sound, its steps, the playhead, mute / solo / rec badges and its level. Dials: *swing · level · steps · pan* (KNOB 2 on a muted track unmutes it).
- **Layers** — while a layer button is held: 16 tiles (the white keys) and the knobs' dials, in the layer's colour.
- **DRUMS** (EDIT or SEQ tapped on TRACKS with the drum track) — **grid**: the 16 sounds × 16 steps, levels as shades, ratchets as notches; dials *sound · step · hit · level* (KNOB 1 plays the sound it picks, KNOB 2 the step it moves to). The **keys** are the steps of the sound: a white key sets its step (heard) or clears it, the first four black keys pick the page of steps (1–16 … 49–64); the keys light the sound's steps. **kit**: 16 pads that flash on every hit; dials *kit · level · reverb · pan*. EDIT / SEQ tapped, or SELECT, switches grid ↔ kit (the kit page: the keys play the pads).
- **REC READY / FREE TAKE** — while REC is armed: the tracks, then **mode**, **length** and **start** on KNOB 1–3 (4-3-2-1 during a count-in); during a free take: the seconds and the loop it makes.
- **Holds** — the ring of REC (clear) while held.
- **SONG** — the section chain.
- **Sound pages** (ENV, LFO, FX, SEL, EDIT, ARP, SEQ, GLO, SAVE) — the full synth, colour-coded.

## The sound bank

153 starting points for any style: house and techno, hip-hop, trap and plugg, drum & bass, amapiano, synthwave, lo-fi, ambient, soul. Every one is a full patch on one of the twelve engines: change it, save your own (32 user presets), or load your own samples. **PRESETS** browses them on a synth track **by kind** — basses, keys, organs, pads, leads, plucks and bells, stabs — the kind shown next to the name (the engine follows); your own presets come after. Every sound is level-matched: they all come out as loud at the same LEVEL. SLOOP starts (on a new project) at **90 BPM** with *808 BOOM* on track 1, *RHODES* on track 2, *LOFI FLUTE* on track 3 and the 808 kit on track 4.

| Kind | Sounds (engine) |
| --- | --- |
| **Bass** | 808 BOOM, 808 DIRTY, 808 SLIDE, SUB BASS, PLUGG BASS — they slide between held notes, two octaves under the keys · REESE, WOBBLE, ACID 303 (the resonant acid line, sliding where notes overlap), FUNK BASS, MONO BASS (ANALOG) · FM BASS, BASS GTR (DIGITAL) · CZ BASS (PHASE) · ROUND BASS (FM6) · FAT BASS (TRIO) · WOW BASS (VOICE) · GB BASS (LOFI) · UP BASS, DEEP BASS (SAMPLE: a real upright) · PLUCK BASS (PHYS) · NES BASS (LOFI) · SAW BASS (ANALOG) |
| **Keys** | RHODES, DX RHODES, WURLI, M1 PIANO (the house piano), AFRO KEYS (afro house, amapiano), CLAV (DIGITAL) · GRAND PNO (SAMPLE: a Steinway grand; long notes fade as on the real one), DUSTY PNO, LOFI KEYS (the same grand through an old sampler) · SOFT KEYS (PHASE) · TINE EP (FM6) · FM GRAND (DIGITAL) |
| **Organ** | SOUL ORGAN, GOSPEL, JAZZ ORGAN, DIRTY B3, HOUSE ORGN (the 90s house organ: bass lines and chords) (WHEEL) · DRAWBARS (FM6) · ACCORDION (TRIO: a musette, two reeds a little apart) · ROCK ORGAN, CHAPEL, REGGAE ORG (WHEEL) |
| **Pad** | WARM PAD, DARK STR, ATMOS PAD (ANALOG) · SAW PAD, ENSEMBLE (TRIO: the 70s string machine) · GLASS PAD (DIGITAL) · SOFT PAD (FM6) · CZ STRING (PHASE) · LOFI CLOUD, VIBE HAZE, STR CLOUD, SHIMMER, DRONE (GRAIN) · CHOIR AAH, SOUL OOH (VOICE) · BOWED MTL, CELLO BOW, GLASS BOWL (PHYS) · WIND, OCEAN (NOISE) · CZ PAD (PHASE) · VOX PAD (VOICE) · PNO FREEZE, HORN CLOUD (GRAIN) · SINE PAD (ANALOG) · PULSE PAD (TRIO) |
| **Lead** | SUPERSAW (eight detuned saws: trance, EDM), G-FUNK LD, FAT LEAD, PAN FLUTE (ANALOG) · SYNC LEAD, HOOVER (TRIO) · TALKBOX, HARMONICA (VOICE) · GAME LEAD (LOFI) · LOFI FLUTE (SAMPLE) · FLUTE DUST (GRAIN) · NZ ARCADE (NOISE) · WAVE LEAD (LOFI) · CZ LEAD (PHASE) · ROBOT (VOICE) · PWM LEAD (ANALOG) · SQR LEAD (TRIO) |
| **Pluck & bell** | TRAP PLUCK (ANALOG) · RESO PLUCK (PHASE) · PLUGG BELL, TRAP BELL, MUSIC BOX, KALIMBA, MARIMBA, XYLOPHONE, GLOCKEN, CELESTA, STEEL DRUM, HARP (DIGITAL) · VIBES (SAMPLE) · 8BIT ARP (LOFI) · GLASS BELL, WOOD BARS, NYLON PICK (FM6) · STR PLUCK, SITAR, PHYS HARP, BELL TREE, MODAL BAR, THUMB PNO, NYLON GTR, STEEL GTR, MUTED GTR, KOTO, BANJO, TANPURA, CHIMES, BIG BELL, VIBRA BAR, STEEL PAN, WOOD BLOCK (PHYS) · 1BIT BEEP (LOFI) · CZ RESO (PHASE) · TUBE BELL, FM PLUCK (DIGITAL) |
| **Stab** | MIN STAB, MIN7 STAB, RAVE STAB, DUB CHORD (dub techno, into the delay) (TRIO: one key plays the chord) · SYN BRASS (ANALOG) · CZ BRASS (PHASE) · BRASS SECT (FM6) · 80S POLY (TRIO) · HORN STAB, STRING STB (SAMPLE) · CHIP CHORD (LOFI) · POWER STAB (TRIO) |
| **FX** | SCRATCH — scratch, backspin, rewind across the keys · GM KIT (SAMPLE) · HAND DRUM, MEMB TOMS, TABLA, CONGA, TIMPANI (PHYS) · RAIN, NZ METAL, VINYL, HISS, RISER, NZ SNARE, BITCRUSH, RADIO (NOISE) · CHIP NOISE (LOFI) |

The sampled sounds (SAMPLE engine, **SET**: PIANO (a grand), BASS, VIBES, HORNS, STRGS, FLUTE, SCRCH, PERC) are free recordings (CC0: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi), retuned and coloured like a record through an old sampler.

### FM6: six-operator FM and DX7 patches

**FM6** is the classic six-operator FM synthesis — the sound of the DX7: electric pianos, bells, glassy pads, slap and round basses, brass. It is msfa, the synthesis core of Dexed, ported to whole-number arithmetic by Leo Kuroshita for Felucca 1.0. Each synth track playing FM6 has a full **patch**: six operators with their own four-stage envelopes, keyboard scaling, velocity, ratio or fixed frequency and detune; 32 algorithms, feedback, the LFO, the pitch envelope. FM6 plays six voices per track; its own envelopes shape every note, so the track's ADSR does nothing here.

On the FM-1, the eight **EDIT** values are macros on top of the patch:

| EDIT | Does |
| --- | --- |
| **ALG** | *PAT* = the patch's algorithm, 1–32 another one |
| **FB** | more feedback (0–7): brighter, then noisy |
| **MLVL** | the level of every modulator (−36 … +36 dB): the brightness |
| **MRAT** | the modulators' ratio up (ratio mode only): other harmonics |
| **MEG** | the modulators' envelopes slower (+) or faster (−) |
| **VMOD** | how much velocity brightens the note |
| **DTUN** | spreads the carriers apart in pitch: a chorused, wider sound |
| **PTCH** | loads a patch: **F1–F8** the factory ones, **B1–B27** your bank |

The track's FLT moves MLVL (so LFO → FLT and the matrix still brighten it), SHP the feedback, PIT the pitch.

**Your own patches** live in the web editor's **FM6** panel (Sound tab, when the selected track plays FM6): edit every operator, **Send to track** (it plays at once; tick *Send while editing* to hear every change), **Store in bank** (B1–B27, on the FM-1's flash; stop the song first). **Import SysEx** reads a DX7 file — one voice (163 bytes) or a 32-voice bank (4104 bytes, pick a voice), several in one file, and damaged ones as far as they go — so the thousands of DX7 and Dexed patches on the web play on the FM-1 (2.5: or drop the .syx file on the panel). **Store cartridge in bank** (2.5) stores a whole cartridge at once: tick up to 27 of its voices (the first 27 are ticked) and one write puts them in B1, B2… in order, after asking before it replaces anything; the rest of the bank stays. Choose **also add them to the user presets** and each voice gets a user preset with its name, playing its B slot: on the FM-1, PRESETS and SELECT find them by name. **Export SysEx** and **Export bank as SysEx** write them back for Dexed or a real DX7. A project keeps the track's PTCH, not the patch itself: a patch you sent is the track's until it loads another, so store it in the bank to keep it with the project. A user preset of an FM6 sound keeps the macros and PTCH the same way. The backup holds the bank.

## Drum kits

37 kits, and your own (USR1–USR4, USR3+4, and the synthesised SYN1–SYN4 of 2.5) — **PRESETS** on the drum track, KNOB 1 on the kit page, or the editor. 1–5 are a sampled acoustic kit (CC0 recordings of a real snare, hi-hat, toms and cymbals) and its treatments; 6–37 are synthesised, so they cost almost no memory. Every synthesised kit has 16 sounds of its own, one per white key — KICK 2 and SNARE 2 are other sounds, not the same one retuned (the long 808 in TRAP, the log drum in AMAPIANO, the rumble in TECHNO). Each sound is built like on the classic machines: a tuned body with a pitch drop and a hold before it fades, a second partial for the drum heads, a click for the attack, noise through a resonant filter, drive. Softer hits are darker as well as quieter. The levels are measured: every kit is as loud as the others, each sound at its place in the mix.

| # | Kit | Style | # | Kit | Style |
| --- | --- | --- | --- | --- | --- |
| 1 | ACOUSTIC | studio | 20 | ELECTRO | electro |
| 2 | DEEP | soft | 21 | DISCO | disco |
| 3 | TIGHT | punchy | 22 | GARAGE | UK garage |
| 4 | BRIGHT | bright | 23 | JUNGLE | drum & bass |
| 5 | DUST | dusty | 24 | DUBSTEP | bass music |
| 6 | 808 | hip hop | 25 | DEMBOW | reggaeton |
| 7 | 909 | house | 26 | AMAPIANO | amapiano (log drum) |
| 8 | 606 | acid | 27 | AFRO | afrobeat |
| 9 | 80S | 80s pop | 28 | LATIN | latin |
| 10 | VINTAGE | rhythm box | 29 | TRIBAL | tribal |
| 11 | TRAP | trap | 30 | SYNTHWV | synthwave |
| 12 | DRILL | UK drill | 31 | CHIP | chiptune |
| 13 | BOOMBAP | hip hop | 32 | ARCADE | video game |
| 14 | LO-FI | lo-fi | 33 | GLITCH | glitch |
| 15 | PHONK | phonk (melodic cowbell) | 34 | INDUSTR | industrial |
| 16 | HOUSE | house | 35 | HYPER | hyperpop |
| 17 | D.HOUSE | deep house | 36 | AMBIENT | ambient |
| 18 | TECHNO | techno | 37 | JAZZ | jazz (brushes) |
| 19 | MINIMAL | minimal | | | |

The kit is saved with projects and song sections. MIDI notes in on the drum channel (10) play the nearest of the 16 sounds. Kits **38–42** are yours: **USR1–USR4** and **USR3+4** (below).

### Your own drum kits (KIT USR1–USR4, USR3+4)

A sample slot can be a drum kit: a sound of yours on each of the drum track's 16 lanes, one per white key (KICK on F3 … COWBELL on G5). Make it in the web editor, page **Drum kit**:

1. Drop WAV files on the **16 pads** (KICK, KICK 2, SNARE, CLAP, HAT, OPEN HAT, PEDAL, RIM, SNARE 2, LOW TOM, HI TOM, CRASH, RIDE, SHAKER, CONGA, COWBELL), or **Choose files** to add several at once: they are sorted onto the pads by their names (*kick*, *bd*, *snare*, *hh*, *open*, *crash*…; a second kick goes to KICK 2). Click a pad's wave to hear it.
2. Each pad has **Pitch** (±12 semitones), **Gain** and **Length** (a cut ends with a short fade, no click).
3. **Where it goes:** **USR3+4**, the big kit (about 15 s: the editor shares the sounds out over USR3 and USR4 by itself; USR1 and USR2 stay free for your instruments), or a single slot, **USR1**–**USR4** (about 7.4 s). Each choice shows what it holds now, and what a send would replace. The meter shows the time used of that space, at 22 kHz mono. Too long? Shorten the long sounds (crashes, open hats) or press **Fit the slot**.
4. Name it, **Send**. Then **Use … on the drum track** selects track 4 and sets its KIT (or turn KIT yourself: USR3+4 is the last one).

Everything the drum track does works with it: steps, levels, ratchets, fill conditions, the grid page, the keys, MIDI on the drum channel (a note plays its lane's sound), the track filter, the slicer, mute. The closed hat cuts the open one. A lane without a sound is silent, and so is an empty slot. A slot is a kit or an instrument, your choice: for example, USR1 and USR2 as instruments on tracks 1–3 (SAMPLE), and a big kit on USR3+4. **Save as ZIP** keeps the kit's 16 WAVs to share it; **Open ZIP** (or dropping a .zip) loads one back.

## Your own samples (USR1–USR4)

Four slots of about 7.4 s each hold your own sounds (USR4 from 2.4), played by a synth track: engine **SAMPLE**, **SET** = USR1 … USR4, or by the drum track as a kit (above). Load them from the web editor's **Samples** page, in three steps:

1. **Choose a slot.** Four tiles show what each slot holds (its name, how full it is); the page says when sending will replace something (or half of your USR3+4 kit).
2. **Make the sound**, one of two ways:
   - **From files (one note per file)**, for an instrument: drop WAV files (or click to choose them), up to 16, any rate, mono or stereo. Each plays at its own note, the keys between play the nearest one, pitched. The note is read from the file name (`KEYS_C4.wav`, C4 = 60) or set in the list; a keyboard picture shows which keys play which file; ▶ plays a file; the meter shows the time used of the slot.
   - **Chop a recording**, for a loop, a break or a phrase: one recording cut into pieces, one per key (CHOP, below).
3. **Send it and play it:** name it, **Send to USRn**, then **Play this slot on track 1, 2 or 3** sets that track to SAMPLE with SET = USRn for you.

- **CHOP:** open or drop a recording (WAV, MP3, AIFF…) and cut it into up to 16 chops, one per key — live with **TAP** (or the space bar) while it plays (*snap to the hit* puts each tap on its attack), **Find hits**, **Grid** or **Equal parts**; then keep the chops you want (the box on each chop, **Keep all**, **Keep none**, or **K**), set a chop's length (the slider under the chops, or drag the handle at the bottom of the wave; **Up to the next marker** undoes it) or press **Fit to slot** when they are too long together — a recording of any length works, the slot takes about 7.4 s of chops — then send it in step 3, or **Download WAVs** (the kept chops only, each with its own number).

## Song mode

A song is up to 16 steps of 4 sections, **A–D** (each holds the four tracks: sounds, patterns, kit). Make it live, by playing:

1. Make a loop (the verse). Hold **SAVE** and press the **5th white key** (*save A*). Change the loop (the chorus) and save it into **B** with the 6th key, a bridge into **C**, an end into **D**. Saving over a used section asks for the key again within 3 s.
2. **Play the sections live:** hold SAVE and press white key **1–4**. Playing, the section starts on the next bar, every track from its first step, always in time; stopped, it becomes the loop at once.
   **Quick chain:** keep SAVE held and tap more section keys — *A B B C*, any order, repeats allowed, up to 8 — then let go: the first plays on the next bar as usual, then each next one after the previous has played its **pattern length** (the longest track's: a 32-step 1/16 track is 2 bars), round and round. The title line reads *chain A B B C*, the section playing is lit, the next one framed. A single section tap, STOP, or PLAY in song mode ends the chain. SONG REC records what the chain plays.
3. **Record the song as you play it:** SAVE + key **14** (*rec*): from the next bar, every section you play and how many bars it plays are written into the song. Press it again, or STOP, to end: *SONG PARTS 5*. It is saved by itself once you stop.
4. **Play it back:** SAVE + key **13** switches *loop* / *song*; in song mode **PLAY** plays the whole song and stops at the end (your loop is back afterwards).

The **SONG screen** (SAVE tapped on TRACKS, or SAVE + key 16) shows the chain and edits it by hand: **KNOB 1** the step, **KNOB 2** its section, **KNOB 3** its bars, **KNOB 4** the number of steps; **REC** stores the loop into the step's section; **SAVE** (tap) saves the chain; **OCT−** loop / song; **OCT+ twice** loads a section. The four sections are the four project slots.

**Per-track pattern blocks (#142).** Each song entry also has a pattern block per track: the four sections' four track slots are a shared pool of 16 blocks of 64 steps (1,024 track-steps). On the SONG screen, turn **SELECT** to open the **PAT** view; **KNOB 1–4** pick the block for tracks 1–4 at the current entry, and **AUTO** keeps the scene's own block as before. A synth track can use any synth block, the drum track any drum block. The block's LEN, DIV, SWG and GATE travel with it; the entry's scene still supplies the sounds and kit. Save loops into A–D as usual to fill the blocks. For example, four 64-step melody blocks in A–D can play as a 256-step melody across four song entries while the drum track reuses one 8-step block.

## The web editor

Open it from the installer page, or with **`OPEN-EDITOR.bat`** (`http://localhost:8766/webapp/editor/`), in Chrome or Edge with the FM-1 on USB, and press **Connect**. It follows the device live (turn a knob on the FM-1, the editor moves).

**Offline (2.6).** *Download the editor* (under Connect, or on the installer page) saves the whole editor as one file for a computer, `sloop-editor-2.6.html`, also attached to each [release](https://github.com/isod89/sloop-fm1/releases). Double-click it: it opens in Chrome or Edge without internet (Chrome asks once to allow MIDI) and works as the online one. Its sound library (kept in the browser) is its own, apart from the online editor's: move sounds between them with Export / Import, or a backup.

**As an app, also on Android (2.6).** Open the [online editor](https://isod89.github.io/sloop-fm1/webapp/editor/) or the installer once with internet, then *Install the app* (under Connect, or on the installer page; or Chrome's menu → *Install app* / *Add to Home screen*). From then on the SLOOP app opens the editor without internet, and its link to the installer works offline too (with the firmware it installs). It stays the online site kept by the browser, so it uses the same sound library as the online editor, and it takes each new SLOOP version by itself the next time it opens online. On Android, use the app rather than the downloaded file: Chrome on Android does not allow MIDI in a downloaded file.

It looks like the FM-1 (its black screen, the four track colours, its own Terminus font). The side bar has the pages — **Track**: Sound, Sequencer, Tracks; **Sounds**: Library, Samples, Drum kit; **Device**: Projects, Settings — and the FM-1's connection. On top: the page, the messages and the **four tracks** (number, sound, engine): click one to edit it; the selected track's colour is the editor's.

- **Sound** — every parameter of the selected track, as on the device: a card per button (ENV, LFO, EDIT, VOICE, FX, SEL, ARP), its pages as rows of four knobs, one colour per knob. Drag a value up or down like a knob (Shift: fine), or use its bar (click, then the wheel or the arrow keys; double-click: the default). The engines and presets, files; on an FM6 track the **FM6** panel (the patch, the bank, SysEx import and export).
- **Sequencer** — the pattern settings and the steps, as the device's tiles (click one; the **step list** below takes typed note names). On the **drum track**: a grid of the 16 sounds × the steps, with the **kit**. Choose a **level** (GHOST, SOFT, NORM, HARD) and a **roll** (x1–x4), then click: a hit; click it again (same level and roll): cleared; Shift+click: one level louder. Click a step (a cell of the grid, a drum column): its **nudge** and its **parameter locks** (add one, pick the parameter, set or delete it) below the grid; a step with either carries a mark.
- **Tracks** — the four channel strips (level, pan, mute; SOLO and REC shown as on the device).
- **Library**, **Samples** (with CHOP), **Drum kit** (your own kits, [above](#your-own-drum-kits-kit-usr1usr4-usr34)), **Projects**, **Settings** (GLOBAL, **MASTER**: DUST, DUCK, FILT, ROLL; DRUMS).
- **Backup** (Projects tab): **Save a backup** writes everything on the FM-1 to one file (SLOOP-backup-DATE.json): the music you are working on, the sections A–D, the 32 user presets, the FM6 bank, the samples USR1–USR4 (your drum kits with them) and the settings (colours, calibration, the song order, the lights, SYNC, MIDI OUT). **Restore from a file** puts it all back — what is on the FM-1 is replaced. A damaged file is refused before anything is written, every object is checked as a load checks it, and each one is written as a save writes it (a cut-off restore never leaves half an object). Stop the song (PLAY) before restoring.

The protocol is documented in [web/EDITOR_PROTOCOL.md](web/EDITOR_PROTOCOL.md) (v9). The editor writes presets and the FM6 bank to flash only while the song is stopped, as the FM-1 does.

## Sound design pages

The full Felucca engine is underneath (all of it in [GUIDE.md](GUIDE.md#16-every-page-knob-by-knob)): twelve synthesis engines (analog, 4-op FM, 6-op FM with DX7 patches, phase distortion, lo-fi chip, sampler, formant voice, three-oscillator, tonewheel organ, granular, physical models, noise), envelopes (with a pitch punch for the 808s), LFO, arpeggiator, scales and chords, glide and voice modes, per-track drive, INSERT effect (2.6: SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR), slicer and HP / LP filter, ANALOG's filter as LP, BP or HP (2.6), tempo-synced envelope (ENV SYNC) and LFO (LFO 2: SYNC, TRIG, POL) (2.6), chorus / delay / reverb sends (a stereo chorus, a tempo delay — 1/4 to 1/32, triplets, dotted 1/8 and 1/16 — a stereo reverb built as a feedback delay network: dense, no metallic ring), 32 user presets, 4 projects.

## MIDI keyboards

SLOOP takes MIDI from two places at once:

- **The MIDI IN jack** (3.5 mm TRS, on the FM-1): a keyboard or a pad controller with a MIDI output, through a TRS-to-DIN MIDI adapter. If nothing plays, try the other type of adapter (type A / type B).
- **USB**, from a computer or a phone (a DAW, a MIDI routing app) or a USB MIDI host box. A USB keyboard plugged straight into the FM-1 cannot work: both are USB devices, and a USB link needs a host.

| MIDI channel | Plays |
| --- | --- |
| 1, 2, 3 | synth tracks 1, 2, 3 (2.6: GLO → MIDI → CH1, CH2, CH3 set any channel for each) |
| 10 | the drum track (the nearest of its 16 sounds; GLO → MIDI → CH4 changes the channel) |
| the others | the selected track: set your keyboard to channel 4 and it follows ALGORITHM (2.6: GLO → MIDI → OTHER = OFF ignores them) |

**Your own channels (2.6).** For an external sequencer with its own channels (drums 10, bass 2, pad 11, lead 8…): GLO → **MIDI** sets each track's channel (CH1, CH2, CH3, CH4 the drums: OFF or 1–16, in and out; two tracks never share one) and GLO → **MIDI 2** the rest: **IN**, **OTHER** (SEL: the channels no track has play the selected track; OFF: ignored), **OUT**, **BEND**. Notes, CCs and MIDI out follow. Settings of the FM-1, kept through power-off.

Your sequencer uses the other channels for other gear? GLO → MIDI 2 → **IN = CH 1 … CH 16** (2.6): SLOOP then answers that one channel only, on the selected track, and ignores the rest.

**MIDI clock in:** GLO → SYSTEM → **SYNC** = **USB** or **TRS** (INT: SLOOP's own tempo). START plays from the top, CONTINUE carries on where it stopped, STOP stops; the tempo (BPM) follows the master, and the steps follow its 24 pulses a beat, so SLOOP cannot drift away from it. When the clock stops for half a second, PLAY on the FM-1 plays at its own tempo again. SYNC is a setting of the FM-1: it stays when you load a project.

**MIDI out:** what you play on the keys always goes out on USB MIDI (each track on its channel: 1–3 the synths, 10 the drums). GLO → MIDI 2 (or SYSTEM) → **OUT** = **SEQ** sends what the sequencer, the arp and the rolls play too — every note is ended, STOP ends whatever was still on, and notes that came in from a computer or the jack are never sent back (no MIDI loop). Set a DAW track to record the FM-1's MIDI and you get the pattern as notes; or let SLOOP drive another synth. Like SYNC, MIDI is a setting of the FM-1. The SYSTEM page reads, on KNOB 1 to 4: **OUT** (KEYS / SEQ), **SYNC**, **IN** and **CPU** (while no computer is connected: the **USB** link's state instead).

**MIDI CCs (2.5, the standard map of Felucca 1.1.5):** the knobs of a MIDI controller set the sound of the track the channel plays (as the notes), 0–127 over the parameter's range, as a knob would. Other CCs (mod wheel…) are ignored. **Sustain** (CC 64) and **pitch bend** work from 2.6: the pedal holds the notes you let go until it is up (recorded as heard); the bend's range is GLO → MIDI 2 → BEND (1–12 semitones, default 2).

| CC | Sets |
| --- | --- |
| 5 | GLIDE |
| 7 | LEVEL (on the drum channel: GLO → DRUMS → LVL) |
| 10 | PAN |
| 71 | the engine's resonance (RES or Q: ANALOG, TRIO, VOICE, NOISE; the others ignore it) |
| 72 · 73 · 75 | release · attack · decay |
| 74 | the track's FILTER: 64 off, lower a low-pass, higher a high-pass (every engine, the drums too) |
| 91 · 93 · 94 | the reverb, chorus and delay sends (on the drum channel 91 and 94 are GLO → DRUMS → REV and DLY) |

**MIDI LEARN (2.6, after Felucca 1.5):** any knob of your controller onto any parameter of a track. **GLO + F#3** (the top line shows *LEARN*), turn the knob of SLOOP you want (*T1 CUT: SEND A CC*), move the controller's knob (*CC 21 = T1 CUT*); more knobs if you like; **GLO + F#3** again to finish. A learned CC sets that track's parameter on any channel and no longer does what the map above gave it; up to 16. Bank select, mod wheel, data entry, expression, sustain and the channel-mode CCs are never learned. Kept through power-off and projects, and in the web editor's backups; HOME menu → SYSTEM → **MIDI LEARN CLEAR** (OCT+) forgets them all.

**Clock only:** GLO → MIDI 2 → **IN** = **CLOCK** makes SLOOP take only the clock and START / CONTINUE / STOP from MIDI, and ignore every incoming note (and CC) — for a DAW or a sequencer that sends notes to other gear on the same cable. **NOTES** (the default): notes and clock, as before. A note-off still gets through, so nothing held when you switch is left hanging. A setting of the FM-1, as SYNC.

Bluetooth MIDI is not supported: SLOOP, like Felucca, never switches the radio on.

## USB audio: record on a computer

On USB the FM-1 is also an audio input, named **Felucca**: 44.1 or 48 kHz (2.5: the host picks; phones and apps that only take 48 kHz work too), 16-bit stereo, class compliant, so no driver is needed. In your DAW or in Audacity, choose that input and record: you get the master output, exactly what the headphones play (after DUST, DUCK and FILT; the click and the count-in too, if they are on).

**Its level: HOME menu → USB AUDIO.**

- **MASTER** (default): the recording follows the MASTER knob, as the headphones do. Keep MASTER well up while you record.
- **FULL**: a fixed level, as with MASTER all the way up, kept from clipping by the output limiter, whatever the knob. MASTER then only sets the headphones: the right choice for an audio interface or a computer input with no level control of its own.

USB AUDIO is a setting of the FM-1: it stays as you left it. MIDI, the web editor and the installer keep working on the same cable while the computer records.

- The first time, the computer sees the FM-1 as a slightly different device (MIDI + audio) and sets it up again; the MIDI port keeps its name.
- The audio input comes from Felucca 1.0 (Leo Kuroshita): the same code, adapted to SLOOP.

## The visualiser

On the TRACKS screen, tap **HOME**: the whole screen becomes a visualiser of what SLOOP plays. **SELECT** steps through twelve styles (the name shows a second; the last one chosen is kept with the settings); **HOME** again, or any page button, closes it. The keys, PLAY, REC and the layers work as ever (a layer held shows its screen, then the visualiser comes back); KNOB 1–4 do nothing meanwhile, and the tempo is GLO + SELECT.

| # | Style | What it shows |
| --- | --- | --- |
| 1 | **OSCILLOSCOPE** | the mix's wave, standing still |
| 2 | **SPECTRUM** | 32 bands, lows to highs, with caps that fall |
| 3 | **SPECTROGRAM** | the spectrum scrolling down, black → blue → green → yellow → white |
| 4 | **LISSAJOUS** | the stereo image: the wider the cloud, the wider the sound |
| 5 | **VU METERS** | tracks 1–4 in their colours and the mix, with peak holds |
| 6 | **CIRCLE** | the wave round a ring that swells on every kick |
| 7 | **TAPE** | two reels turning with the song, the level on the head, the bar and the tempo |
| 8 | **LCD** | the tempo in seven-segment digits, the bar and beat, four track meters |
| 9 | **BOUNCE** | a ball per track, kicked up by its notes |
| 10 | **ORBIT** | four planets turning in 1, 2, 4 and 8 beats, sized by their track, round a sun that pulses with the mix |
| 11 | **WIRES** | a string per track, set swinging by its notes |
| 12 | **SLOOP** | the logo alive: the sail's four bands are the tracks (growing with their level, flashing on a note), the dial the mix's level, the boat rocks on its wave |

It sees the mix as if **MASTER** were all the way up, so the picture does not follow the volume knob: with MASTER turned down, even to 0, it moves as at full volume. It only reads what the audio already leaves for the screen (that mix, the tracks' levels and notes, the clock): it costs the sound nothing.

## Lights

Hold **HOME** for the menu: **LIGHTS**, **KEYS** and **NOTES** are together there (with **USB AUDIO**, the level of the USB audio input: see [USB audio](#usb-audio-record-on-a-computer), and **USB SERIAL**, a serial console for developers: OFF by default, as macOS 13–15 do not show the USB audio input while it is on; a change takes effect at the next start). The menu is in four sections, as the pages are — **SCREEN** (COLOR, ZOOM), **LIGHTS** (LIGHTS, KEYS, NOTES), **AUDIO** (LOWCUT, USB AUDIO, USB SERIAL), **SYSTEM** (HARDWARE CALIBRATION, ABOUT): **SELECT** goes from one to the next, **KNOB 1, 2, 3** set the section's rows (each row shows its knob's colour), PRESETS moves the cursor, OCT+ steps the cursor's setting round or opens it, OCT− closes. They are saved with the settings of the FM-1, not with a project: loading a project or NEW PROJECT does not change them.

- **LIGHTS** — OFF, LOW, MID, HIGH: every button glows at that level, so its label can be read in the dark (on a black FM-1 the labels are unreadable unlit). What is on — the page, PLAY, REC, an octave — stays at full light and still blinks as before.
- **KEYS** — OFF, C KEYS, WHITE KEYS, ALL KEYS: the Cs, every white key, or every key (2.4), glow at the LIGHTS level too (KEYS turns LIGHTS on at LOW if it was off). Played keys and the layer landmarks keep their own light.
- **NOTES** — ON: on the selected synth track, the notes sounding light their keys, played live or by the sequencer (the drum track always does). Since 2.4 a note lights its key for at least a tenth of a second, as a drum hit does, so the short notes of the sequencer show too. By @renebohne. It works on every page and in every layer: where the keys play or erase notes (EDIT, ARP, SAVE, SEL) the notes are lit — in SEL the scale and on the drum track in EDIT the sounds of the pattern then glow dimly underneath; where the keys are tiles (FX effects, SEQ steps, GLO mute / solo) the notes glow dimly and the tiles keep their full light.

The glow is a short pulse on every scan of the panel (about 900 times a second): no flicker. LOW, MID and HIGH are 0.5, 1 and 2 µs a scan; the landmarks (keys 1, 5, 9, 13 while a layer is held) and the notes under the tiles glow at 4 µs, a lit LED is about 95 µs.

## Specifications

| | |
| --- | --- |
| Tracks | 3 synth parts (8 voices shared) + drums (16 sounds, 6 voices) |
| Sounds | 153 presets on 12 engines (browsed by kind, level-matched), 6-operator FM with DX7 SysEx import and a 27-patch bank, 8 sampled sets (CC0), 4 slots for your own samples (USR1–USR4) |
| Sequencer | 64 steps per track, own length and division each (1/32 to two bars); chords with a level and ratchet per note; drums with a level and ratchet per sound; ties, slide; per-step nudge (±½ step in 1/64), parameter locks (24 per track, any sound parameter) and fill conditions (fill only / no fill); swing 0 (straight) to 100 (MPC 75 %); one sample-accurate clock for steps, arp, rolls, slicer and song (no drift) |
| Performance | layers (hold a button: keys and knobs change job): punch-in FX, erase, note repeat, step entry, key / chords, mute / solo / fill / tap tempo; live sections on the bar and a quick chain of up to 8 |
| Drum kits | 37 (5 sampled, 32 synthesised, 16 sounds each), plus your own: USR1–USR4 and USR3+4 (about 15 s) |
| Effects | 27 punch-in effects (DJ kills, rewind, freeze…); master DUST, DUCK, DJ filter; per track drive, slicer, a one-knob HP / LP filter, sends to a stereo chorus, a tempo delay (dotted 1/8 and 1/16 too) and a stereo reverb; master limiter |
| Recording | live, quantised as heard (latency-compensated), overdub; records at once while playing; free take sets loop length and tempo, or the tempo set, from the first note or a one-bar count-in |
| Memory | undo / redo, 4 projects, 32 user presets, 27 FM6 patches, autosave of the working project, song of 4 sections × 16 steps × 1–64 bars |
| Audio | 44.1 kHz, fixed-point DSP; USB audio input (the master output, 16-bit stereo at 44.1 or 48 kHz, class compliant) |
| MIDI | USB class-compliant in / out; TRS MIDI IN (3.5 mm jack); channels 1–3 the synths, 10 the drums, 4–16 the selected track (2.6: each track's channel in GLO → MIDI); MIDI clock in (USB or TRS), with or without the notes (IN = CLOCK); the sequencer to MIDI out (GLO → MIDI 2 → OUT = SEQ) |
| Update | over USB from the browser (package SHA-256 and CRC checked) |

## Rescue, going back, credits

- **USB rescue:** hold **OCT−** alone while switching on (*SLOOP USB RESCUE*), then install again.
- **Interrupted install:** the FM-1 stays in update mode; press Install again and it finishes. A damaged package is refused, and the FM-1 keeps waiting for a good one.
- **Back to the official firmware:** save a backup with the editor first. Then use M-VAVE's own updater, **M-UPGRADE** (m-vave.com → Downloads → PC Software), with the official **FM-1** firmware (PC Firmware → FM-1, **V16**, `FM-1.fwsc`); close every other app that uses MIDI first. If M-UPGRADE does not find the FM-1 (SLOOP shows up on the computer under its own name, and some systems' M-UPGRADE then does not list it): open **Clipper**'s installer page (https://isod89.github.io/clipper-fm1/webapp/installer/) and use its **Return to the official firmware** (it works with SLOOP on the FM-1: no need to install Clipper) with that `FM-1.fwsc` (V16 or V15; the file is checked before anything is written). To come back to SLOOP, install it again and restore your backup.
- **Credits:** SLOOP is based on Felucca by Leo Kuroshita (@kurogedelic), Hügelton Instruments — engines, sequencer, editor and installer. Played-note key lights: @renebohne (pull request #11). The web editor's local audio preview (the firmware's engines in the browser, WebAssembly): @ordenador, Mario Faúndez Vidal (pull request #120). The knob acceleration (KNOB ACCEL) and the LEVEL / PAN glide in 2.7: after JIANT FM by juanjiant-bit. MIDI CC 74 on each engine's cutoff in 2.7: after @renebohne (pull request #71). The second core and 38 KB of RAM in 2.7: andrerezemini (pull request #111), on the dual-core start of Charles Vestal (X0X) and keremimo (Melodee). TRS MIDI input buffer fix: Felucca [Salt] by ChanceTheMaker, found by keremimo. Knob reading, MIDI input, overload shedding, LED glow, key debounce, MIDI clock, the USB audio input and the return to the official firmware after Felucca 1.0 / 1.0.1. INSERT, LFO SYNC / TRIG / POL, ENV SYNC, the ANALOG filter types, note LEN, MIDI LEARN and the latched-arp fix (#191) after Felucca 1.4 / 1.4.1 / 1.5; the live drum mutes after Felucca 1.4.1; Program Change (@renebohne, Felucca PR #179), the 1/4D delay and the REV / ECHO THROW after Felucca 1.5.1; in 2.7 the arp modes REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK and CHORD after Felucca 1.5.1. These Felucca features were first asked for by Wulgaren, etyrnal, benjaminguerrer, gospodindilly-ops, Armstrong1980, oMauNaProducer, lostfictions and planist79 (Felucca discussions #78, #104, #154, #170, #173, #175, #177, #178; issue #191). And thanks to everyone who commented, tested and reported on SLOOP: most of 2.6 comes from you. Font: Terminus and Terminus Bold (SIL OFL 1.1). Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi (all CC0). PHASE: CrispyZebra (GPL). FM6: msfa from Dexed by Google Inc. and Pascal Gauthier (Apache-2.0), ported to integer C for Felucca 1.0 by Leo Kuroshita. VOICE after klattsch (MIT). Interface ideas after teenage engineering's pocket operators and EP-133, Elektron's step entry and Akai's MPC (swing, note repeat, erase) — SLOOP is not affiliated with any of them.
- **Licence:** GPL-3.0, no warranty. M-VAVE and FM-1 are trademarks of their owners; SLOOP is not affiliated with them. Drum kit names describe styles; they do not refer to any product.
