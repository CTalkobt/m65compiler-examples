# vector_fonts — the toolchain's Hershey vector fonts drawn by <tgi.h> (tgi_load_vectorfont from the disk)
#
# Usage:
#   make          Build vfdemo.prg and vfdemo.d81 (the program, four fonts and their COPYING)
#   make check    Build vfcheck.prg and vfcheck.d81 (no key: draws, then reports)
#   make clean    Remove build artifacts
#   make run      Run in xemu with the disk in drive 8

ROOT = ../../..
include $(ROOT:%/..=%)/tools.mk

# the toolchain's fonts (font45 path: lib/build/fonts in a build tree, lib/cc45/fonts installed)
FONTS_DIR ?= $(shell $(FONT45) path)
FONTS = futural timesr scripts gothiceng

.PHONY: all clean run check

all: vfdemo.d81

vfdemo.prg: main.c $(STDLIB)
	$(CC45) -O2 $(INCLUDES) main.c -o vfdemo.prg

vfcheck.prg: main.c $(STDLIB)
	$(CC45) -O2 -DVF_CHECK $(INCLUDES) main.c -o vfcheck.prg

# the fonts as USR files (tgi_load_vectorfont opens "rb"), and COPYING: the acknowledgements the fonts' licence
# wants distributed with them
%.d81: %.prg
	@test -f "$(FONTS_DIR)/COPYING" || { echo "vector_fonts: no fonts in '$(FONTS_DIR)' (make lib, or FONTS_DIR=...)"; exit 1; }
	rm -f $@
	$(DISK45) create $@ -n "VECTOR FONTS" -i "VF"
	$(DISK45) add $@ $< "$(basename $<)"
	for f in $(FONTS); do $(DISK45) add $@ "$(FONTS_DIR)/$$f.vfn" "$$(echo $$f | tr a-z A-Z).VFN" -t usr || exit 1; done
	$(DISK45) add $@ "$(FONTS_DIR)/COPYING" "COPYING" -t seq

check: vfcheck.d81

clean:
	rm -f vfdemo.prg vfcheck.prg vfdemo.d81 vfcheck.d81

run: vfdemo.d81
	xemu-xmega65 -prgmode 65 -8 vfdemo.d81 -prg vfdemo.prg
