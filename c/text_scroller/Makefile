# Text Scroller example for cc45 / MEGA65
#
# Demonstrates mixed C and assembly:
#   main.c       — scroll logic, string handling, game loop
#   scroll_hw.s45  — hardware screen manipulation (byte shift, VSYNC, colour)
#
# Usage:
#   make              Build scroller.prg
#   make clean        Remove build artifacts
#   make run          Build and run in xemu (if available)

ROOT = ../../..
include $(ROOT:%/..=%)/tools.mk
TARGET = scroller.prg
OBJS = main.o45 scroll_hw.o45

.PHONY: all clean run

all: $(TARGET)

main.o45: main.c
	$(CC45) -O2 $(INCLUDES) -c main.c -o main.o45

scroll_hw.o45: scroll_hw.s45
	$(CA45) -c scroll_hw.s45 -o scroll_hw.o45

$(TARGET): $(OBJS) $(STDLIB)
	$(LN45) -m -basic -o $(TARGET) $(OBJS) $(STDLIB) > map.txt

clean:
	rm -f $(OBJS) main.o45.s45 $(TARGET) map.txt

run: $(TARGET)
	xemu-xmega65 -prg $(TARGET)
