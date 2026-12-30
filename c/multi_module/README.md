# multi_module

Multi-file project with shared header, separate compilation of 3 modules, and linking.

```
make              Build program.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make clean        Remove build artifacts
make disasm       Generate annotated disassembly listings
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#multi_module).
