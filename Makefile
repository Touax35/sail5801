#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
#

#==============
# Configuration
#==============

PROJECT_DIR := $(shell pwd)
ROM_FILE ?= ${PROJECT_DIR}/etc/PC-1500.ROM

# Sail configuration
SAIL_DIR ?= $(shell opam var sail:share 2>/dev/null || echo "")
SAIL ?= $(shell opam var sail:bin 2>/dev/null || echo "")/sail
SAIL_OUTFILE := cpu_sail
SAIL_FLAGS := -c --c-no-main --c-include cpu_rts.h -o ${SAIL_OUTFILE}

# Feature flags (can be overridden: make V_REGISTER=1)
V_REGISTER ?= 0
LOG_LEVEL_ALL ?= 0
USE_NEW_MNEMONICS ?= 0

# Sail source selection
SAIL_SRC ?= src/sail/cpu.sail
SAIL_DEFINES :=
ifeq ($(V_REGISTER),1)
  SAIL_DEFINES += -DV_REGISTER
endif
ifeq ($(LOG_LEVEL_ALL),1)
  SAIL_DEFINES += -DLOG_LEVEL_ALL
endif
ifeq ($(USE_NEW_MNEMONICS),1)
  SAIL_DEFINES += -DUSE_NEW_MNEMONICS
endif

# C compiler and flags
CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra
CFLAGS += -Wno-switch

# SDL3 configuration
SDL_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl3 2>/dev/null)

# GMP configuration (with Homebrew fallback on macOS)
GMP_CFLAGS := $(shell pkg-config --cflags gmp 2>/dev/null || echo "-I$(shell brew --prefix 2>/dev/null)/include")
GMP_LIBS := $(shell pkg-config --libs gmp 2>/dev/null || echo "-L$(shell brew --prefix 2>/dev/null)/lib -lgmp")

# Include and library paths
SAIL_LIBS := -I${SAIL_DIR}/lib -lz ${GMP_LIBS}
CFLAGS += ${GMP_CFLAGS} ${SDL_CFLAGS} -I${SAIL_DIR}/lib -I${PROJECT_DIR}/src/c -I${PROJECT_DIR}
LDFLAGS += ${SDL_LIBS} ${SAIL_LIBS}

# Source files
C_SRC := cpu_sail.c ${PROJECT_DIR}/src/c/*.c ${SAIL_DIR}/lib/*.c
SAIL_SOURCES := $(shell find src/sail -name "*.sail" 2>/dev/null)

#==============
# Targets
#==============

.PHONY: all build run list clean clean_all test help

all: build

build: cpu_sail
	@echo "Build complete: ./cpu_sail"

run: build
	./cpu_sail -b 0xC000,${ROM_FILE}

list: SAIL_SRC := src/sail/list.sail
list: build
	./cpu_sail

test:
	@echo "No tests implemented yet. See docs/project/issues.md"

help:
	@echo "Usage: make [target] [VAR=value]"
	@echo ""
	@echo "Targets:"
	@echo "  all              Build the emulator (default)"
	@echo "  build            Compile cpu_sail binary"
	@echo "  run              Build and run the emulator"
	@echo "  list             Build and generate ISA listing (CSV)"
	@echo "  test             Run tests (not yet implemented)"
	@echo "  clean            Remove generated files"
	@echo "  clean_all        Remove all artifacts (including generated code)"
	@echo ""
	@echo "Configuration variables (override with make VAR=value):"
	@echo "  V_REGISTER=1              Enable V register (default: 0)"
	@echo "  LOG_LEVEL_ALL=1           Enable detailed logging (default: 0)"
	@echo "  USE_NEW_MNEMONICS=1       Use new instruction mnemonics (default: 0)"
	@echo "  SAIL_SRC=path             Sail source file (default: src/sail/cpu.sail)"
	@echo "  ROM_FILE=path             PC-1500 ROM file (default: etc/PC-1500.ROM)"
	@echo "  CC=compiler               C compiler (default: gcc)"
	@echo "  CFLAGS=flags              C compilation flags (default: -O2 -Wall -Wextra)"
	@echo ""
	@echo "Examples:"
	@echo "  make                      Build with defaults"
	@echo "  make V_REGISTER=1         Build with V register enabled"
	@echo "  make list V_REGISTER=1    Generate ISA listing with V register"
	@echo "  make LOG_LEVEL_ALL=1 run  Build with logging and run"

#==============
# Build Rules
#==============

cpu_sail: cpu_sail.c
	${CC} ${CFLAGS} ${C_SRC} ${LDFLAGS} -o $@
	@echo "Linked: $@"

cpu_sail.c: ${SAIL_SOURCES}
	@if [ -z "${SAIL_DIR}" ]; then \
		echo "Error: Sail not found. Run: opam install sail"; \
		exit 1; \
	fi
	@if [ -z "${SAIL}" ] || [ ! -x "${SAIL}" ]; then \
		echo "Error: Sail compiler not found at ${SAIL}"; \
		exit 1; \
	fi
	SAIL_DIR=${SAIL_DIR} ${SAIL} ${SAIL_FLAGS} ${SAIL_DEFINES} ${SAIL_SRC}
	@echo "Generated: $@"

#==============
# Cleanup
#==============

clean:
	rm -f cpu_sail cpu_sail.c cpu_sail.h cpu_main.ml *.o
	@echo "Cleaned generated files"

clean_all: clean
	@echo "Full cleanup complete"
