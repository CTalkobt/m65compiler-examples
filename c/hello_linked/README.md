# hello_linked

Minimal linked C program showing the `cc45 -c` + `ln45` relocatable build workflow.

```
make              Build hello.prg
make MACHINE=c64  The same for the C64 (MACHINE=c64u: a C64 Ultimate; make clean first)
make clean        Remove build artifacts
make run          Build and run in xemu (if available)
```

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#hello_linked).
