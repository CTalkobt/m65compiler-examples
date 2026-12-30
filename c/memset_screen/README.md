# memset_screen

Fill screen with character codes 0-255, demonstrating memset with direct screen RAM writes.

Build it with `make` (from this folder, after building the tools: `make` at the top), or `make MACHINE=c64` for the C64 (its 40x25 screen at `$0400`; `make clean` first).

More, and its screen: [doc/examples](https://github.com/CTalkobt/M65Compiler/blob/main/doc/examples/README.md#memset_screen).
