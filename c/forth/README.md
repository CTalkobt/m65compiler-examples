# forth

A tiny Forth, a calculator you can program.

```
make              Build forth.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make check        Build the test (a script of lines), run it in xemu, check $C0C0
make clean        Remove build artifacts
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#forth).
