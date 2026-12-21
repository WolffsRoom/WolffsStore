# Store soundtracks

The five raw loops are 24 kHz mono signed 16-bit little-endian PCM. They were
converted from the supplied New_Standard OST WAV masters without changing
duration or adding silence. `manifest.json` records source paths, hashes and
sample counts. The existing synthesized Original mode is in src/audio.c.

Default: Darkness_Original/Wolffs_Room_Darkness_Loop.wav.
By time: Morning 06–12, Afternoon 12–18, Night 18–24, Dawn 00–06 (local Vita clock).
Saved IDs 0..4 retain their meaning; Darkness=5, Dawn=6. New settings default to 5.
