# sid_tunes

A six-voice tune on the C64's SID, or on a C64 Ultimate's SIDs: the library's tune player (`<audio_tune.h>`), `tune_update` once a frame from the main loop. Voices 1-3 (SID 1: melody, bass, drums) are the whole tune on a stock C64; built for a C64 Ultimate, `sid_detect()` finds the SIDs its menu maps and voices 4-6 (harmony, a pad, an arpeggio) sound on the second.

```
make                  Build sid_tunes.prg for a C64 (tune45 convert makes music.c of music.txt)
make MACHINE=c64u     Build it for a C64 Ultimate (-DC64U: sid_detect; make clean first)
make play             Play the tune on the PC (tune45 play)
make clean            Remove build artifacts
make run              Build and run in VICE (x64sc), if it is installed
```

On a C64 Ultimate, map a second SID (an UltiSID or a socket) at `$D420`-`$D7E0` in its menu: the screen shows the SIDs found.
