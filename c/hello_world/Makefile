# Hello World example for cc45 / MEGA65
#
# Usage:
#   make              Build hello.prg
#   make clean        Remove build artifacts
#   make run          Build and run in xemu (if available)

ROOT = ../../..
include $(ROOT:%/..=%)/tools.mk
TARGET = hello.prg

.PHONY: all clean run

all: $(TARGET)

hello.o45: hello.c
	$(CC45) -O2 $(INCLUDES) -c hello.c -o hello.o45

$(TARGET): hello.o45 $(STDLIB)
	$(LN45) -basic -o $(TARGET) hello.o45 $(STDLIB)

clean:
	rm -f hello.o45 hello.o45.s45 $(TARGET)

run: $(TARGET)
	xemu-xmega65 -prg $(TARGET)
