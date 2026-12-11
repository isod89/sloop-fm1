# Your own wavetables

Drop files here, commit and push: the next build puts them in the WAVE engine.

Name each file `N_NAME.ext`, where `N` (1 to 8) is the factory table it replaces and `NAME` is what the screen
shows (up to 7 characters).

| File | What is read |
| --- | --- |
| `3_growl.vitaltable` | a Vital wavetable |
| `5_pad.vital` | a Vital preset's first wavetable (`5_pad@2.vital` the second, `@3` the third) |
| `8_mine.wav` | a wavetable WAV: cycles of 2048 samples one after another |

Only a table's first source (wave, line or audio file) is read. Vital's modifiers (wave fold, warp, filters),
its envelopes, filters and effects are **not** imported: this brings in the waveforms, not the patch.
Each table is reduced to 8 frames.

Only add wavetables you have the right to share if your repository is public.
