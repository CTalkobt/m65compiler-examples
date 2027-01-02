# Build all examples
#
# Usage:
#   make                  The portable examples and the MEGA65's, for the MEGA65
#   make MACHINE=c64      The portable examples and the C64's, for the C64
#   make MACHINE=c64u     The same for a C64 Ultimate (-DC64U)
#   make clean            Clean all examples
#
# c/ holds the portable examples (either machine), mega65/ those that need
# the MEGA65's own hardware, c64/ the C64's (tools.mk: MACHINE).

MACHINE ?= mega65
export MACHINE

# examples for either machine
PORTABLE = \
	c/hello_world \
	c/hello_linked \
	c/multi_module \
	c/ext_tour \
	c/unit_convert \
	c/game_of_life \
	c/memset_screen \
	c/text_scroller \
	c/vic4_colors \
	c/forth \
	c/vector_fonts \
	c/stdlib/string_h \
	c/stdlib/stdlib_h \
	c/stdlib/ctype_h \
	c/stdlib/math_h

# the MEGA65's own hardware (DMA, far memory, the VIC-IV, audio DMA,
# Ethernet, overlays, BASIC 65)
MEGA65 = \
	mega65/c/palette_fade \
	mega65/c/bitfield_registers \
	mega65/c/sprite_demo \
	mega65/c/far_scroller \
	mega65/c/invaders \
	mega65/c/mandelbrot \
	mega65/c/musicgen \
	mega65/c/calc_graph \
	mega65/c/rtc_clock \
	mega65/c/keyboard_viewer \
	mega65/c/sample_player \
	mega65/c/rogue \
	mega65/c/hanger \
	mega65/c/fcm_graphics \
	mega65/c/fonts \
	mega65/c/tgi_demo \
	mega65/c/tgi_images \
	mega65/c/bob_demo \
	mega65/c/bob_rrb \
	mega65/c/particles \
	mega65/c/comets \
	mega65/c/ping \
	mega65/c/ntptime \
	mega65/c/traceroute \
	mega65/c/chat \
	mega65/c/fortune \
	mega65/c/https_get \
	mega65/c/wget \
	mega65/c/weather \
	mega65/c/sshterm \
	mega65/c/sshkeys \
	mega65/c/map_decode \
	mega65/c/tunes \
	mega65/c/drums \
	mega65/c/glamlambs \
	mega65/c/overlays \
	mega65/c/mapped_overlays \
	mega65/c/far_functions \
	mega65/basic/c_routines

# the C64's and the C64 Ultimate's
C64 = \
	c64/c/colony_rescue \
	c64/c/sid_tunes

ifeq ($(MACHINE),mega65)
SUBDIRS = $(PORTABLE) $(MEGA65)
else
SUBDIRS = $(PORTABLE) $(C64)
endif

.PHONY: all clean $(SUBDIRS)

all: $(SUBDIRS)

$(SUBDIRS):
	@echo "--- Building $@ ---"
	@$(MAKE) -C $@

clean:
	@for dir in $(PORTABLE) $(MEGA65) $(C64); do \
		echo "--- Cleaning $$dir ---"; \
		$(MAKE) -C $$dir clean; \
	done
