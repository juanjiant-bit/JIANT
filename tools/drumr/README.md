# DRUM-R's kit (V10.9.68)

DRUM-X's REAL voices (`firmware/src/drumx_real.c`) play hits rebuilt from an analysis of recorded ones. The data is
`firmware/src/drumx_real_kit.h` (~11 KB), made here:

1. `mixref.py`: Karoryfer's Gogodze Phu Vol II (CC0, https://github.com/sfzinstruments/karoryfer.gogodze-phu-vol-ii),
   each hit's close mic + overhead + front, their onsets aligned (`mix_*.npy`).
2. `objetos.py`: R OBJECT's four (wood, plate, glass, a drop), DRUM-R's own modal models; the clap is DRUM-R v4's
   model's hits.
3. `an2.py`: each hit's modes (ESPRIT on the decimated body), the fundamental's glide, the attack raw, the texture's
   band envelopes.
4. `export_lite3.py`: one hit an articulation (the loudest), up to 8 modes, the attack 7 ms mu-law, the texture's 12
   bands (dense frames as bytes, then 4-bit steps), the force's model (the softest layer against the loudest: a tilt),
   each lane's level -> `drumr_lite3.bin`.
5. `kit_header.py drumr_lite3.bin firmware/src/drumx_real_kit.h`.

The scripts work in the folder they run in (the analysis' files beside them).
