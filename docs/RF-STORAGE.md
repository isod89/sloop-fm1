# Reserve the factory radio storage

The 1 MiB FM-1 NOR contains factory/board-specific radio storage, even when
the firmware does not use Bluetooth. On the stock V15 unit documented in
[Optimist's memory map](https://github.com/w0ts/optimist/blob/209c1f7fc9e443b0552cf80447cb45c07b2c65a7/docs/MEMORY-MAP.md),
the SDK VM at 0xE8000 contains calibration and settings; the BTIF sector is
0xE9000. Protect 0xE7000–0xE9FFF conservatively (including the adjacent sector,
regardless of firmware feature flags). Do not program or erase these three
sectors with the sample, project, settings, rescue or update paths.

SLOOP 2.4–2.8.5 placed USR4 at 0xE7000–0xFAFFF, overlapping all three sectors.
A short sample could leave the calibration intact, while a long sample or a
whole-slot erase could overwrite it. This layout uses the existing 72 KiB
region at 0xEA000–0xFBFFF instead. USR1–3 (80 KiB each), all projects and
settings retain their addresses. No factory trim values are synthesized,
copied from another device or written back.

## Your old USR4

1. Before any firmware switch, stop playback and **Save a backup** in the
   web editor's Projects tab. Keep the file.
2. If you upgraded without a backup, this firmware can still identify the
   old FSMP sample if its header, every zone, length and full audio CRC are
   valid. It plays from the old address **read-only** and is included in a
   normal backup as object 35. Invalid samples are not exported as arbitrary
   radio bytes. If a validated old sample overlaps the relocated slot, the
   firmware always preserves it rather than guessing which bytes to erase.
3. In Samples, choose an unused USR1, USR2 or USR3, then **Copy USR4 from
   backup** and reopen the saved file. That operation imports the same ADPCM
   bytes, zone pitches and loops without re-encoding. It works even for a
   full 80 KiB old sample. Select the destination slot in SAMPLE/GRAIN or
   the drum KIT as appropriate. Nothing automatically erases or moves the
   old sample. If all three other slots are occupied, retain the backup file
   and explicitly choose which slot to replace.
4. A full restore containing the same legacy object restores the other
   objects and leaves the read-only one unchanged. A different/empty object
   35 is refused before restoring anything. An oversized legacy file cannot
   be restored to the new 72 KiB slot. Use the single-sample copy above.

Legacy data that passes validation is deliberately *not* migrated in place.
Old and new ranges overlap; an interruption could destroy the only source,
and 80 KiB does not fit in 72 KiB. This firmware blocks writing and erasing
legacy USR4; accordingly, it remains read-only until the old layout is no
longer present. The recovery archive is durable off-device.

If stock calibration has already been overwritten, this patch prevents more
damage but cannot recreate the original. A matching official stock firmware
and normal boot may regenerate it; this is not a guarantee and stock restore
may erase user data. Export first, never copy trims from another unit, and
verify the particular device using a radio-capable firmware. Downgrading to
old SLOOP or another unpatched firmware can recreate the problem: one
firmware cannot enforce a write restriction on code that is no longer running.

The ordinary updater retains its existing foreign-updater record search, but
both its record sweep and low-level erase/program range reject the three
protected sectors. The stock updater's own staging address is not verified;
this change does not claim to constrain the stock updater or third-party
firmware.

**Remaining upstream loader limitation:** its foreign-record search checks
every eligible sector's final 256 bytes for a CRC16-valid update record. A
byte sequence in ordinary sample data could coincidentally match. The
protected RF sectors are excluded absolutely, but a matching sequence in
USR1–3, relocated USR4, or the part of an old USR4 outside the reserved
sectors can still cause that sector to be erased during an update. This
pre-existing behavior is intentionally not changed here: stock's record
location has not been measured. The backup before an update remains
important. The sample editor and normal storage paths do not perform that
record search.

Older SLOOP editors ignore the optional SMP_INFO tail and see the
conservative 72 KiB capacity. A lengthless USR4 upload is rejected before
erase; USR1–3 continue to accept it. The updated source editor accepts the
old uniform-capacity reply and the old firmware ignores the newly supplied
length. This is editor protocol compatibility with **SLOOP**, not a claim
that proprietary stock V15/V16 implements the SLOOP sample commands.
