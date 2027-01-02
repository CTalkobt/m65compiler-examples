# colony_rescue — a horizontally scrolling rescue shooter for the C64
#
# Usage:
#   make                  colony_rescue.prg for a C64 (or a C64 Ultimate: MACHINE=c64u)
#   make art              art.c and art.h again from the pictures in mkart.py
#   make clean            remove build artifacts
#   make run              build and run in VICE (x64sc), if it is installed

MACHINE ?= c64
ROOT = ../../../..
include $(ROOT:%/..=%)/tools.mk
ifeq ($(MACHINE),mega65)
  $(error colony_rescue is a C64 example: make MACHINE=c64 or MACHINE=c64u)
endif

TARGET = colony_rescue.prg

.PHONY: all clean run art

all: $(TARGET)

main.o45: main.c art.h
	$(CC45) -O2 $(INCLUDES) -c main.c -o main.o45

art.o45: art.c art.h
	$(CC45) -O2 $(INCLUDES) -c art.c -o art.o45

$(TARGET): main.o45 art.o45 $(STDLIB)
	$(LN45) -basic -o $(TARGET) main.o45 art.o45 $(STDLIB)

art:
	python3 mkart.py

clean:
	rm -f $(TARGET) *.o45 *.o45.s45

run: $(TARGET)
	x64sc -autostart $(TARGET)
