# tgi_images — <tgi.h>'s images: a ball grabbed with tgi_getimage, stamped
# with tgi_putimage (masked, scaled) and bounced with a save-under
#
# Usage:
#   make              Build tgi_images.prg
#   make check        Build imgcheck.prg (200 frames, then reports)
#   make clean        Remove build artifacts
#   make run          Build and run in xemu (if available)

ROOT = ../../../..
include $(ROOT:%/..=%)/tools.mk
XEMU = xemu-xmega65

TARGET = tgi_images.prg

.PHONY: all clean run check

all: $(TARGET)

main.o45: main.c
	$(CC45) -O2 $(INCLUDES) -c main.c -o main.o45

$(TARGET): main.o45 $(STDLIB)
	$(LN45) -basic -M tgi_images.map -o $(TARGET) main.o45 $(STDLIB)

check: main.c $(STDLIB)
	$(CC45) -O2 -DIMG_CHECK $(INCLUDES) main.c -o imgcheck.prg

clean:
	rm -f main.o45 main.o45.s45 $(TARGET) tgi_images.map imgcheck.prg

run: $(TARGET)
	$(XEMU) -prgmode 65 -prg $(TARGET)
