# vic4_colors

Steps the border and background colours through a struct overlay on `$D020`/`$D021`, ending on white with black text.

```
make              Build vic4_colors.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make clean        Remove build artifacts
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#vic4_colors).
