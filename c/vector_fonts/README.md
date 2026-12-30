# vector_fonts

The toolchain's Hershey vector fonts drawn by `<tgi.h>`: four of the fonts it ships (`font45 path`) loaded from the
program's disk with `tgi_load_vectorfont`, a line in each, then futural at text scale 2.

```
make              Build vfdemo.prg and vfdemo.d81 (the program, four fonts and their COPYING)
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make check        Build vfcheck.prg and vfcheck.d81 (no key: draws, then reports on the text screen)
make clean        Remove build artifacts
make run          Build and run in xemu with the disk in drive 8 (if available)
```

The fonts go on the disk as USR files (`tgi_load_vectorfont` opens them with `fopen(name, "rb")`), found with
`font45 path` (`FONTS_DIR=...` to take them from elsewhere). Their licence allows any use provided its
acknowledgements go with the font data, so `COPYING` from the same directory goes on the disk too.

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#vector_fonts).
