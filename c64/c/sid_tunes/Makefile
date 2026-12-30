# sid_tunes — a six-voice tune on the C64's SID, or a C64 Ultimate's SIDs
#
# Usage:
#   make                  sid_tunes.prg for a C64 (one SID: voices 1-3)
#   make MACHINE=c64u     for a C64 Ultimate (sid_detect: voices 4-6 on its second SID)
#   make play             the tune on the PC (tune45 play)
#   make clean            remove build artifacts (do this before changing MACHINE)
#   make run              build and run in VICE (x64sc), if it is installed

MACHINE ?= c64
ROOT = ../../../..
include $(ROOT:%/..=%)/tools.mk
ifeq ($(MACHINE),mega65)
  $(error sid_tunes is a C64 example: make MACHINE=c64 or MACHINE=c64u)
endif

TARGET = sid_tunes.prg

.PHONY: all clean play run

all: $(TARGET)

music.c music.h: music.txt
	$(TUNE45) convert music.txt -o music.c

main.o45: main.c music.h
	$(CC45) -O2 $(INCLUDES) -c main.c -o main.o45

music.o45: music.c
	$(CC45) -O2 $(INCLUDES) -c music.c -o music.o45

$(TARGET): main.o45 music.o45 $(STDLIB)
	$(LN45) -basic -o $(TARGET) main.o45 music.o45 $(STDLIB)

play:
	$(TUNE45) play music.txt

clean:
	rm -f $(TARGET) music.c music.h *.o45 *.o45.s45

run: $(TARGET)
	x64sc -autostart $(TARGET)
