# tools.mk — where an example's Makefile finds the toolchain (#934)
#
# Each example's Makefile sets ROOT (the compiler's tree, from its directory:
# ../../.. for examples/c/NAME) and includes this file. In the compiler's
# repository (these examples are its submodule examples/) and with its tools
# built there, they are ROOT/bin's, with ROOT/lib's headers and libraries.
# Anywhere else, an installed toolchain (make install) on PATH: cc45 finds
# its own headers, and the libraries are in its PREFIX/lib/cc45 (the tools
# named by their full paths: a rule may list one as a prerequisite).
# Setting M65_BIN (a directory, with a / at its end) or M65_LIB chooses
# others.

ifneq ($(wildcard $(ROOT)/bin/cc45),)
  M65_BIN ?= $(ROOT)/bin/
  M65_LIB ?= $(ROOT)/lib/build
  INCLUDES = -I$(ROOT)/lib/include
  M65_IN_TREE = 1
else
  M65_BIN ?= $(dir $(shell command -v cc45 2>/dev/null))
  M65_LIB ?= $(abspath $(M65_BIN)../lib/cc45)
  INCLUDES =
  M65_IN_TREE =
  ifeq ($(M65_BIN),)
    ifneq ($(filter-out clean,$(or $(MAKECMDGOALS),all)),)
      $(error No MEGA65 toolchain: build the compiler (these examples are its submodule examples/: make in m65compiler), or put an installed cc45 on PATH (make install), or set M65_BIN)
    endif
  endif
endif

# MACHINE=c64 (or c64u: a C64 Ultimate, -DC64U) builds a portable example for
# the C64 (cc45 --target=c64, the C64's library); the MEGA65 otherwise
MACHINE ?= mega65
ifeq ($(MACHINE),c64)
  M65_TARGET = --target=c64
else ifeq ($(MACHINE),c64u)
  M65_TARGET = --target=c64 -DC64U
else ifneq ($(MACHINE),mega65)
  $(error MACHINE=$(MACHINE): mega65, c64 or c64u)
endif

CC45 = $(M65_BIN)cc45 $(M65_TARGET)
CA45 = $(M65_BIN)ca45 $(M65_TARGET)
LN45 = $(M65_BIN)ln45 $(filter --target=%,$(M65_TARGET))
AR45 = $(M65_BIN)ar45
DISK45 = $(M65_BIN)disk45
TUNE45 = $(M65_BIN)tune45
FONT45 = $(M65_BIN)font45
BASIC45 = $(M65_BIN)basic45
OBJDUMP = $(M65_BIN)objdump45
PACK45 = $(M65_BIN)pack45
ifeq ($(M65_TARGET),)
  STDLIB = $(M65_LIB)/c45.lib
else
  STDLIB = $(M65_LIB)/c64/c64.lib
endif
