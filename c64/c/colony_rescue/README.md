# colony_rescue

A horizontally scrolling rescue shooter for the C64. Raiders drop out of the sky to carry off the colonists walking on the planet. Shoot them down, catch a colonist as they fall (or land beside one), and fly up to three at a time back to the base. A raider that gets away with a colonist turns into a hunter.

The screen is split without interrupts: the main loop waits for raster lines, so the score bar and the scanner stay still while the playfield scrolls a pixel at a time. The VIC-II sees bank 3 (`$C000`): the screen, the sprite images and a character set of the ROM's letters (`__c64_charrom`) and the game's own tiles. It uses all eight sprites, the collision register and three SID voices, and it keeps to 50 frames a second.

Joystick in port 2: move, and fire. With no input on the title screen a demo plays itself; fire starts a game.

```
make                  Build colony_rescue.prg for a C64
make MACHINE=c64u     Build it for a C64 Ultimate (the same game)
make art              Make art.c and art.h again from the pictures in mkart.py
make clean            Remove build artifacts
make run              Build and run in VICE (x64sc), if it is installed
```
