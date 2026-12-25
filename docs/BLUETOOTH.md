# Bluetooth headphones on SLOOP 2.8.5 (test build)

**First connection:** hold HOME, turn SELECT to **BT**, press OCT+ to enter. Put your headphones into pairing mode. Use PRESETS to select their name; press OCT+ to connect. The FM-1 plays through its speaker while searching and connecting. It switches to headphones only after the music stream opens. The master volume knob still controls your mix. For timing-critical live playing, use the speaker or wired headphones; Bluetooth adds latency.

**Next time:** leave Bluetooth enabled. After a successful pairing, stop playback and give the normal settings autosave a few seconds before powering off. The FM-1 can remember two paired devices; it automatically reconnects only to the last selected/used one, never silently routing to another saved headset. Open BT and press OCT+ on its selected saved device for an immediate direct reconnect, even during cooldown. Discovery is not required for a saved device. SAVED means a genuine pairing was established. If they are absent the speaker continues. If a connected headset vanishes abruptly, detecting the lost link can take up to four seconds; then the speaker takes over and the FM-1 retries even while the BT page is open. Three unsuccessful attempts are followed by a 30-second quiet interval. If they are claimed by another phone/Mac, the FM-1 can request the connection again using its pairing, but the headphones decide whether they will accept it. Apple automatic switching may need to be disabled on that device; the FM-1 cannot force the AirPods to abandon another source. **Use Speaker** turns off automatic reconnection without deleting the pairing. To remove a saved headset, select it and confirm with SAVE twice. Scanning never interrupts an active stream. USB audio and the scope keep the original mix.

**RF calibration:** the radio refuses to start if all four board-specific calibration records cannot be read. If the menu says RF CALIBRATION MISSING, return to a matching, officially checksummed stock FM-1 firmware first and let it boot normally. A normal boot may recreate a missing calibration, but this is not guaranteed; verify the device's own full calibration before enabling the experimental radio. Never use calibration records from a different device. Previous SLOOP USR4 occupied the calibration sectors. All builds in this source tree reserve the 12 KiB range 0xE7000–0xE9FFF, and moves USR4 to 0xEA000 with 72 KiB (the other three remain 80 KiB). Export any existing USR4 before switching; validated legacy samples remain read-only and recoverable via the [shared recovery procedure](RF-STORAGE.md). Bank formats and settings otherwise stay unchanged.

This is an experimental **source-only** contribution, not an upstream SLOOP release. Use the editor from the same source checkout (`web/editor.html`); do not use older deployed/offline editors for sample restore. The RF-safe firmware refuses a legacy USR4 upload without a validated size, before erasing anything. Backup files made by the editor omit live Bluetooth addresses and bond keys; those stay in the device settings side record. Back up the entire instrument, including projects, settings and all USR slots, before flashing or returning to stock. A full backup containing an oversized old USR4 cannot restore that sample to the protected 72 KiB slot. Copy it losslessly into USR1–3 using the source editor. If the exact read-only old sample is still present, restoring its own backup skips those unchanged bytes. No automatic sample migration is performed. Older unpatched SLOOP maps USR4 across RF sectors; reverting and writing or erasing USR4 can destroy calibration again.

The firmware uses Optimist's Bluetooth Classic A2DP source (SBC). Host simulations cannot test RF, pairing with a specific AirPods generation, audio deadline misses under real radio load, or hardware latency. The current optional profile encodes SBC on the audio path; dense four-track playback, simultaneous USB/BT, thermal/stack headroom and long-running audio deadlines have not yet been measured on all supported hardware. Only A2DP source output is supported: no A2DP sink, BLE MIDI, microphone input or Wi-Fi. Do not assume X0X/Optimist/SLOOP have interchangeable banks: back up projects on the currently installed firmware before considering a firmware switch.

## Rebuild

Follow [the pinned Optimist native toolchain setup](https://github.com/w0ts/optimist/blob/209c1f7fc9e443b0552cf80447cb45c07b2c65a7/BUILDING.md#how-the-toolchain-runs)
to get the three SDK files and pi32v2-llvm drop-in 23.1.8-4. The tested build used Python 3.12 with Pillow; put that Python on PATH so the disassembler also finds it. Its setup helper verifies the downloaded toolchain and SDK checksums:

```sh
git clone --recursive https://github.com/w0ts/optimist.git
(cd optimist && git checkout 209c1f7fc9e443b0552cf80447cb45c07b2c65a7 && \
 git submodule update --init --recursive && python3 tools/optimist.py setup --no-emu)
# In the SLOOP checkout, with the resulting Optimist directory's absolute path:
export PATH="/path/to/optimist/tools/builder/venv/bin:$PATH"
```

```sh
FELUCCA_BT_AUDIO=1 JIELI_DOCKER=0 JIELI_TOOLCHAIN="/path/to/pi32v2-llvm-dropin-23.1.8-4" \
  AC79_SDK="/path/to/sdk" python3 tools/build.py
```

The output is `build/sloop-2.8.5-airpods-reconnect.fwsc`. Bluetooth is off on a fresh install. The original non-Bluetooth build is still available by omitting `FELUCCA_BT_AUDIO`. The test profile uses size optimization and section garbage collection; it fails if the full feature set doesn’t fit. The app, OTA, projects, settings and USR1–USR3 partitions retain their addresses; only USR4 moves to protect stock radio calibration.

## Checks before trying it on hardware

Run `SLOOP_TEST_PACKAGE=build/sloop-2.8.5-airpods-reconnect.fwsc sh tests/run_tests.sh` after the build. The upstream static instruction-cost reference was established with a different compiler; the native drop-in can fail its absolute budget checks even on unmodified SLOOP 2.8.5. With the same native compiler the 18 default-profile cost rows match unmodified SLOOP exactly. The optional Bluetooth profile changes code generation and its real radio/audio deadlines require measurement; do not rewrite the reference budget to silence these differences. The original instrument's reference renders, exact asset rendering, synthetic ADC/DAC/USB routing, pairing policy (including reboot and simulated interrupted NOR writes) and native menu interactions are host tests. For a device checkout, open a project with both USB audio and the speaker audible; pair, play, disconnect, wait for reconnection, select **Use Speaker**, then reboot. Verify a representative busy pattern and existing saves. No part of the build or these host tests writes a connected FM-1.

USB editor status command 78, no arguments, returns eight 7-bit metadata fields: flash known, calibration complete, VM candidate number (1–4), record mask, wrong-length mask, CRC-valid record 187, read error, valid record count. No calibration values or pairing data are transferred.

USB editor status command 79, no arguments, returns five bytes (connection state, automatic reconnect enabled, attempts, pending, successfully paired device count) and a null-terminated status line. It reads no addresses or pairing material and does not start or stop audio.
