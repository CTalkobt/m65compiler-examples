# ext_tour

A tour of cc45's extensions to C, one per line with its check.

```
make              Build ext_tour.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make check        Build it with both calling conventions, run both in
                  xemu, check the screen says every extension works
make clean        Remove build artifacts
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#ext_tour).
