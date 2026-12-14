# SLOOP Wi-Fi Hotspot & Browser Controller

This fork adds a standalone **open Wi-Fi access point** and an **embedded web controller** directly inside SLOOP for the M-VAVE FM-1 — **no router, no Wi-Fi password, no external computer, and zero proprietary JieLi Wi-Fi binaries**.

![SLOOP Wi-Fi Browser Controller](docs/images/sloop-wifi-ui.png)

## Quick Start

1. **Download the firmware:**
   - Open the **Actions** tab of this repository, click the latest green **Build SLOOP Wi-Fi Firmware** run, and download the **`sloop-wifi-firmware`** artifact (`felucca.fwsc`).
2. **Flash to your FM-1:**
   - Flash `felucca.fwsc` using the SLOOP Web Installer (`web/install.html`), M-Flasher / M-UPGRADE, or `m-bootloader`, just like standard SLOOP firmware.
3. **Connect to the FM-1's Wi-Fi:**
   - Power on the FM-1. After the splash screen, it broadcasts an open Wi-Fi network named:
     - **SSID:** `SLOOP-FM1` *(open, no password)*
     - **Address:** `http://192.168.4.1` *(or `http://sloop.fm1`)*
   - Connect your phone, tablet, or laptop to **`SLOOP-FM1`** and open **`http://192.168.4.1`** in your browser.
4. **Toggle Wi-Fi ON / OFF on the FM-1:**
   - Hold **`HOME`** to open the menu -> on the first tab (**`SCREEN`**), turn **Knob 4 (`WI-FI AP`)** or press **`OCT+`** to switch the hotspot between `SLOOP-FM1` (`192.168.4.1`) and `OFF`.

## What You Can Control From the Browser (`http://192.168.4.1`)

- **Transport & Track Bar:** Always-visible Play/Stop, Rec, Undo, Panic, BPM `-`/`+`/Tap Tempo, live CPU %, and 4-track cards (`T1`–`T3` + `DRUMS`) with Mute (`M`), Solo (`S`), and peak meters.
- **`SOUND` (Full Parameter & Rotary Knob Studio):**
  - Switch between all 12 synth engines, factory presets, and 32 drum kits using dropdown pickers or `<` / `>` steppers.
  - Edit every track & global parameter with custom **SVG rotary touch knobs** (vertical drag, double-tap to reset to default) across collapsible **Engine Edit, Envelope, LFO, FX & Insert, Voice & Arp, Pattern, and Global & Master** cards — plus **16-sound `TUNE` & `DECAY`** sliders on the Drum track.
- **`SEQ` (Piano Roll + 16×64 Drum Grid + Live/Store + `.mid`):**
  - **Tracks 1–3 (`NOTES` Piano Roll):** SLOOP 4-box bar (`NOTE`, `PITCH`, `LEN`, `FORCE`), octave zoom/scroll (`OCT -/+`, `ZOOM 16/32/ALL`), live playhead, tap to add notes/chords, drag right edge to resize sustained ties.
  - **Track 4 (16×64 Drum Grid):** All 16 drum lanes (`KICK`..`COWBELL`) across up to **64 steps** in one grid; tap any lane label on the left to audition it, pick hit level (`NORM`/`HARD`/`SOFT`/`GHOST`), and tap pads to program beats.
  - **`Live` / `Store` Mode:** Edit straight onto the FM-1 in `Live`, or draft multiple edits in `Store` and push all at once with **`SEND`**.
  - **Save `.mid` (Download):** Export the selected track (`SAVE TRACK .MID`) or all 4 tracks together (`SAVE ALL .MID`, multi-track `.mid` at the current BPM).
  - **Load `.mid` (Upload):** Import `.mid` files from your phone or laptop (`LOAD .MID`) into the selected track (supports synth chords/ties, GM drums, optional `USE FILE TEMPO`, and **UNDO**).
- **`MIXER`:** 4 tall vertical touch faders (`0–127`), Mute, Solo, `Edit` quick-jump, and per-track Filter / Reverb / Delay controls.
- **`LIVE`:** All **27 Punch-In FX** pads (momentary hold or `LATCH`), **Sections `A`–`D`**, **`LOOP` / `SONG`** mode, **`FILL`** & **`FILL BAR`**, **`REV THROW`** & **`ECHO THROW`**, Master Volume (`KNOB` return), Master DJ Filter, Sidechain Duck, and Vinyl Dust.
- **`SONG`:** Visual step cards (`A`–`D` sections, bar counts, reorder, loop toggle) — `READ` from and `SEND TO FM-1` directly.
- **`PLAY`:** 2-octave multitouch synth keyboard (`OCT -/+`) and 4×4 drum pads.

## Full Official SLOOP Web Editor Over Wi-Fi (`web/editor.html`)

For power features too large to store inside the FM-1's flash (DX7 **FM6** 6-operator editor, **SYN1–4** Drum Synth, **User Samples / Chop**, **Theme Designer**, and **Full Backup / Restore**):

1. Open [web/editor.html](web/editor.html) on your phone or computer while connected to the **`SLOOP-FM1`** Wi-Fi network.
2. Click **`Wi-Fi (192.168.4.1)`** in the sidebar to connect wirelessly over the FM-1's built-in `/api/syx` SysEx-over-HTTP bridge.

## How It Works (Clean-Room Stack)

- Built on the clean-room 2.4 GHz RF + `wl30`/RT3070 Wi-Fi driver from `felucca-bsp` / `fm1-base` (GPL-3.0-only / MPL-2.0) with live per-boot RF calibration (`fm1_rf_cal.h`), an open 802.11 AP, DHCP server (`192.168.4.2–5`), local DNS responder, ARP/ICMP, a mini-TCP + HTTP/1.0 server supporting gzipped flash HTML, CORS, and chunked `POST` bodies (`firmware/src/wifi_net.c`), and a SysEx-over-HTTP bridge (`POST /api/syx` in `firmware/src/wifi_sloop.c`).
- Runs cooperatively in SLOOP's main loop with zero RTOS tasks and zero impact on SLOOP's dual-core audio DSP or flash save layout (`0x97000+`).
- The embedded studio (`firmware/src/wifi_web.html`) is gzip-compressed at build time (`tools/gen_wifi_web.py` -> ~21 KB in XIP Flash) so everything fits inside the standard `0x8DFBC` app slot **with SLOOP's full graphical boot splash intact**, all 12 engines, 32 drum kits, and 8 sample sets; set `FELUCCA_WIFI=0` to build stock SLOOP without Wi-Fi.

## Credits

- **SLOOP** by [isod89](https://github.com/isod89/sloop-fm1), based on **FELUCCA** by Leo Kuroshita (`@kurogedelic`, Hügelton Instruments).
- UI layout and workflow inspired by [sloop-fm1-go](https://github.com/jahlib/sloop-fm1-go).
- Clean-room FM-1 Wi-Fi MAC & 2.4 GHz RF bring-up from [fm1-base](https://github.com/charlesvestal/fm1-base) / Optimist (Henri David, Charles Vestal).
