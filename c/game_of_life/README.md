# game_of_life

Conway's Game of Life on the 80x25 text screen (`$0800`) with wrapping edges; on a C64, its 40x25 screen (`$0400`).

```
make              Build life.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make clean        Remove build artifacts
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#game_of_life).
