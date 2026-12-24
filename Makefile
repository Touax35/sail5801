#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
#

#==============
# Build options
#==============
#
# With no option, the model is strictly the LH5801 of the Sharp PC-1500
# Technical Reference Manual. Each extension is off by default and is
# turned on with NAME=1. See src/sail/cpu_config.sail.

V_REGISTER ?= 0
NEW_MNEMONICS ?= 0
# Not an extension of the CPU: trace comparison with pockemul.json.
LOG_LEVEL_ALL ?= 0

OPTIONS := V_REGISTER NEW_MNEMONICS LOG_LEVEL_ALL
$(foreach o,$(OPTIONS),$(if $(filter-out 0 1,$($(o))),$(error $(o) must be 0 or 1, not "$($(o))")))

SAIL_DEFINES :=
C_DEFINES :=
CFG_PARTS :=
ifeq ($(V_REGISTER),1)
  SAIL_DEFINES += -D V_REGISTER
  CFG_PARTS += v
endif
ifeq ($(NEW_MNEMONICS),1)
  SAIL_DEFINES += -D NEW_MNEMONICS
  CFG_PARTS += n
endif
ifeq ($(LOG_LEVEL_ALL),1)
  SAIL_DEFINES += -D LOG_LEVEL_ALL
  # The C side of the trace (src/c/cpu_rts.c) is compiled only then.
  C_DEFINES += -DLOG_LEVEL_ALL
  CFG_PARTS += log
endif

# Each combination of options has its own build directory, so a change of
# option never reuses objects of another combination.
empty :=
space := $(empty) $(empty)
CFG := $(if $(strip $(CFG_PARTS)),$(subst $(space),-,$(strip $(CFG_PARTS))),strict)
B := build/$(CFG)

#==============
# Tools
#==============

ROM_FILE ?= ../lhconf/rom/pc1500/PC-1500.ROM

# Machine options of the emulator (not CPU options: same build directory).
# CE155=1 plugs in a CE-155 8 KB RAM module (3800H-3FFFH, 4800H-5FFFH).
# XRAM=1 is a development option, not a real module: RAM in the open-bus
# ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH.
# LOAD is a list of ADDR,FILE written into memory after its initialisation,
# before the first instruction, e.g. LOAD=0x3800,prog.bin
# TURBO=1 runs as fast as the host can, instead of at the 1.3 MHz of the CPU.
CE155 ?= 0
XRAM ?= 0
TURBO ?= 0
LOAD ?=
# CE158=1 plugs in a CE-158 (RS-232C and printer interface). Its serial line
# is a pseudo-terminal: the emulator prints the device name, and
# CE158_LINK is a symbolic link to it. CE158_ROM_LOW and CE158_ROM_HIGH are
# the two 8 KB banks of the ROM. CE158_ROM, if you set it, is one 16 KB image
# (low bank, then high bank) that replaces the two banks.
CE158 ?= 0
CE158_ROM_LOW ?= ../lhconf/rom/ce158/CE-158_ROM_SPV_RPU_LOW.bin
CE158_ROM_HIGH ?= ../lhconf/rom/ce158/CE-158_ROM_SPV_SPU_HIGH.bin
CE158_ROM ?=
CE158_ROM_OPTS = $(if $(CE158_ROM),--ce158-rom $(CE158_ROM),--ce158-rom-low $(CE158_ROM_LOW) --ce158-rom-high $(CE158_ROM_HIGH))
CE158_LINK ?= /tmp/pc1500-ce158.tty
# CE150=1 plugs in a CE-150 (color graphic printer). The paper is drawn in a
# second window. CE150_SVG, if you set it, is a file for the paper at exit.
CE150 ?= 0
CE150_ROM ?= ../lhconf/rom/ce150/CE-150.ROM
# TRAM=1 plugs in the TRAMsoft Parallel/Floppy Interface (build tram.rom in ../tram5801 first).
TRAM ?= 0
TRAM_ROM ?= ../tram5801/build/tram.rom
TRAM_D64_8 ?=
TRAM_D64_9 ?=
CE150_SVG ?=
RUN_OPTS := $(if $(filter 1,$(TRAM)),--tram --tram-rom $(TRAM_ROM) $(if $(TRAM_D64_8),--tram-d64 8 $(TRAM_D64_8)) $(if $(TRAM_D64_9),--tram-d64 9 $(TRAM_D64_9))) $(if $(filter 1,$(CE150)),--ce150 --ce150-rom $(CE150_ROM) $(if $(CE150_SVG),--printer-svg $(CE150_SVG))) $(if $(filter 1,$(CE158)),--ce158 $(CE158_ROM_OPTS) --serial-pty $(CE158_LINK)) $(if $(filter 1,$(CE155)),--ce155) $(if $(filter 1,$(XRAM)),--xram) $(if $(filter 1,$(TURBO)),--turbo) $(foreach l,$(LOAD),--load $(l))

SAIL_DIR ?= $(shell opam var sail:share 2>/dev/null)
SAIL ?= $(shell opam var sail:bin 2>/dev/null)/sail
# -O: the C backend reuses its temporaries instead of a malloc (GMP) for each
# one; about 9x faster. See PERFORMANCE.md.
SAIL_FLAGS := -c -O --c-no-main --c-include cpu_rts.h $(SAIL_DEFINES)
# The flat-bus model (src/sail/lh5801.sail) and the functions to keep.
include model.mk
SAIL_SOURCES := $(wildcard src/sail/*.sail)
SAIL_LIB_SRC := $(wildcard $(SAIL_DIR)/lib/*.c)

CC ?= cc
CFLAGS ?= -O2
CFLAGS += -Wno-switch

SDL_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl3 2>/dev/null)
# The paper window of the CE-150 renders SVG with librsvg.
SVG_CFLAGS := $(shell pkg-config --cflags librsvg-2.0 cairo 2>/dev/null)
SVG_LIBS := $(shell pkg-config --libs librsvg-2.0 cairo 2>/dev/null)
GMP_CFLAGS := $(shell pkg-config --cflags gmp 2>/dev/null || echo "-I$$(brew --prefix 2>/dev/null)/include")
GMP_LIBS := $(shell pkg-config --libs gmp 2>/dev/null || echo "-L$$(brew --prefix 2>/dev/null)/lib -lgmp")

INCLUDES := $(GMP_CFLAGS) -I$(SAIL_DIR)/lib -Isrc/c -Isrc/ucsim
LIBS := -lz $(GMP_LIBS) -lm

# Headless parts: no SDL.
HEADLESS_SRC := src/ucsim/rts_stub.c src/c/cpu_mem.c
HEADERS := $(wildcard src/c/*.h src/ucsim/*.h)

EMU := $(B)/cpu_sail
TEST_BIN := $(B)/lh5801_test
LIST_BIN := $(B)/lh5801_list

TEST_ARGS ?=
TEST_SELFTEST := test/selftest/must_fail.lht
# test/cases is valid for each combination of options.
# test/cases-strict needs V_REGISTER=0. test/cases-v needs V_REGISTER=1.
TEST_CASES := $(sort $(wildcard test/cases/*.lht))
ifeq ($(V_REGISTER),1)
  TEST_CASES += $(sort $(wildcard test/cases-v/*.lht))
else
  TEST_CASES += $(sort $(wildcard test/cases-strict/*.lht))
endif

#==============
# Targets
#==============

.PHONY: all build run list test test-ce150 test-ce150-cassette test-config isa isa-check regress clean distclean help

all: build

build: $(EMU)
	@echo "Build complete: $(EMU)"

run: $(EMU)
	$(EMU) $(RUN_OPTS) -b 0xC000,$(ROM_FILE)

# One sorted CSV line for each opcode, for the current options.
list: $(LIST_BIN)
	@$(LIST_BIN) | grep '^...,' | LC_ALL=C sort

# The tests of one combination of options.
# BASIC sessions with a CE-150, without a window (about 3 minutes). They need
# the PC-1500 and CE-150 ROMs, so they are not part of make test.
test-ce150: $(EMU)
	test/ce150_sessions.sh $(EMU)

# Cassette sessions with a CE-150: CSAVE and CLOAD through a tape file and a
# sound file (about 6 minutes).
test-ce150-cassette: $(EMU)
	test/ce150_cassette.sh $(EMU)

test-config: $(TEST_BIN)
	@echo "== model tests ($(CFG))"
	@$(TEST_BIN) $(TEST_ARGS) $(TEST_CASES)

# All tests: the runner self-test, the strict model, the model with the
# V register, and the instruction tables in ISA/.
test: $(TEST_BIN)
	@echo "== runner self-test (every case must be rejected)"
	@$(TEST_BIN) --expect-fail $(TEST_SELFTEST)
	@$(MAKE) --no-print-directory test-config V_REGISTER=0 NEW_MNEMONICS=0 LOG_LEVEL_ALL=0
	@$(MAKE) --no-print-directory test-config V_REGISTER=1 NEW_MNEMONICS=0 LOG_LEVEL_ALL=0
	@$(MAKE) --no-print-directory isa-check

# The two instruction tables: the strict manual, and the V register.
ISA_MAKE = $(MAKE) --no-print-directory list NEW_MNEMONICS=0 LOG_LEVEL_ALL=0
ISA_TABLES := lh5801 lh5801v

build/isa/lh5801.csv build/isa/lh5801v.csv: $(SAIL_SOURCES) $(HEADLESS_SRC) test/runner/lh5801_list.c
	@mkdir -p build/isa
	@$(ISA_MAKE) V_REGISTER=0 > build/isa/lh5801.csv
	@$(ISA_MAKE) V_REGISTER=1 > build/isa/lh5801v.csv

# Fails when the decoder does not give the committed tables.
isa-check: build/isa/lh5801.csv
	@echo "== instruction tables (ISA/*.csv)"
	@for f in $(ISA_TABLES); do \
		LC_ALL=C sort ISA/$$f.csv | diff - build/isa/$$f.csv > build/isa/$$f.diff \
		|| { echo "FAIL   ISA/$$f.csv ('<' committed, '>' decoder)"; cat build/isa/$$f.diff; exit 1; }; \
		echo "PASS   ISA/$$f.csv"; \
	done

# SDCC smoke regression on uCsim (../ucsim5801) with the SDCC tree in
# ../../CCLH5801. Not part of "make test": it needs both projects built.
# Report in build/regression-report/. REGRESS_ARGS replaces --smoke.
REGRESS_ARGS ?= --smoke
regress:
	test/lh5801-regress.py $(REGRESS_ARGS)

# Writes the tables of the decoder to ISA/. Read the diff before a commit.
isa: build/isa/lh5801.csv
	cp $(foreach f,$(ISA_TABLES),build/isa/$(f).csv) ISA/

help:
	@echo "Usage: make [target] [OPTION=1 ...]"
	@echo ""
	@echo "Targets:"
	@echo "  all, build   Build the PC-1500 emulator (needs SDL3)"
	@echo "  run          Build and run the emulator"
	@echo "  list         Print the instruction table of the decoder (CSV)"
	@echo "  test         Run all tests (see test/README.md)"
	@echo "  test-config  Run the tests of the given options only"
	@echo "  isa-check    Compare the decoder with ISA/*.csv"
	@echo "  isa          Write the tables of the decoder to ISA/"
	@echo "  regress      SDCC smoke regression on ../ucsim5801 (needs ../../CCLH5801)"
	@echo "  clean        Remove build/"
	@echo "  distclean    Remove everything that git ignores, except *.json (traces): the tree is then the repository"
	@echo ""
	@echo "Options (default 0 = strictly the LH5801 of the Sharp manual):"
	@echo "  V_REGISTER=1                Add the V register instructions, ME1 SIN/SDE/LIN/LDE"
	@echo "                              and VEJ F8, FA, FC, FE"
	@echo "  NEW_MNEMONICS=1             Disassemble with the new mnemonics"
	@echo "  LOG_LEVEL_ALL=1             Emulator: compare with pockemul.json"
	@echo ""
	@echo "Emulator (make run) options:"
	@echo "  CE155=1                     Plug in a CE-155 8 KB RAM module"
	@echo "  CE158=1                     Plug in a CE-158 (serial line on a pseudo-terminal, CE158_LINK)"
	@echo "  test-ce150   BASIC sessions on the CE-150 (needs the ROMs, about 5 minutes)"
	@echo "  test-ce150-cassette   CSAVE and CLOAD sessions on the CE-150 (about 6 minutes)"
	@echo "  CE150=1                     Plug in a CE-150 (color printer, paper window, CE150_SVG=file)"
	@echo "  XRAM=1                      Extended RAM (development option)"
	@echo "  TURBO=1                     Do not hold the CPU to its 1.3 MHz clock"
	@echo "  LOAD=ADDR,FILE ...          Fill memory with FILE at ADDR before the start"
	@echo ""
	@echo "Other variables: ROM_FILE, CC, CFLAGS, TEST_ARGS, REGRESS_ARGS"
	@echo "The build directory of the current options is $(B)"

#==============
# Build rules
#==============

define check_sail
	@test -x "$(SAIL)" || { echo "Error: Sail compiler not found. Run: opam install sail"; exit 1; }
endef

# Emulator: no symbol prefix, as src/c/cpu_main.c expects.
$(B)/emu/cpu_sail.c: $(SAIL_SOURCES) Makefile model.mk
	$(check_sail)
	@mkdir -p $(B)/emu
	SAIL_DIR=$(SAIL_DIR) $(SAIL) $(SAIL_FLAGS) -o $(B)/emu/cpu_sail src/sail/pc1500.sail

# The microprogram of the VC 1541 drives (--tram-d64). Without ../pc1500 the array is empty.
VC1541_DIR ?= ../pc1500/devices/vc1541
$(B)/emu/vc_ucode.h: tools/gen_vc_ucode.py $(wildcard $(VC1541_DIR)/ucode/dos.uc $(VC1541_DIR)/tools/vcasm.py)
	@mkdir -p $(B)/emu
	python3 tools/gen_vc_ucode.py $(VC1541_DIR) $@

$(EMU): $(B)/emu/cpu_sail.c $(B)/emu/vc_ucode.h $(wildcard src/c/*.c) $(HEADERS)
	$(CC) $(CFLAGS) $(C_DEFINES) $(INCLUDES) $(SDL_CFLAGS) $(SVG_CFLAGS) -I$(B)/emu $(B)/emu/cpu_sail.c src/c/*.c $(SAIL_LIB_SRC) $(SDL_LIBS) $(SVG_LIBS) $(LIBS) -o $@

# Model for the tests: the same Sail options as uCsim (prefix lh_).
$(B)/model/cpu_sail.c: $(SAIL_SOURCES) Makefile model.mk
	$(check_sail)
	@mkdir -p $(B)/model
	@SAIL_DIR=$(SAIL_DIR) $(SAIL) $(SAIL_FLAGS) $(LH5801_SAIL_PRESERVE_FLAGS) --c-prefix lh_ -o $(B)/model/cpu_sail $(LH5801_SAIL_TOP) 2> $(B)/model/sail.log \
		|| { cat $(B)/model/sail.log; exit 1; }

$(TEST_BIN): $(B)/model/cpu_sail.c test/runner/lh5801_test.c src/ucsim/lh5801_model.c $(HEADLESS_SRC) $(HEADERS)
	@$(CC) $(CFLAGS) -w $(INCLUDES) -I$(B)/model $(B)/model/cpu_sail.c test/runner/lh5801_test.c \
		src/ucsim/lh5801_model.c $(HEADLESS_SRC) $(SAIL_LIB_SRC) $(LIBS) -o $@

# Instruction table program.
$(B)/list/cpu_sail.c: $(SAIL_SOURCES) Makefile model.mk
	$(check_sail)
	@mkdir -p $(B)/list
	@SAIL_DIR=$(SAIL_DIR) $(SAIL) $(SAIL_FLAGS) --c-prefix lh_ -o $(B)/list/cpu_sail src/sail/list.sail 2> $(B)/list/sail.log \
		|| { cat $(B)/list/sail.log; exit 1; }

$(LIST_BIN): $(B)/list/cpu_sail.c test/runner/lh5801_list.c $(HEADLESS_SRC) $(HEADERS)
	@$(CC) $(CFLAGS) -w $(INCLUDES) -I$(B)/list $(B)/list/cpu_sail.c test/runner/lh5801_list.c \
		$(HEADLESS_SRC) $(SAIL_LIB_SRC) $(LIBS) -o $@

clean:
	rm -rf build
	rm -f cpu_sail cpu_sail.c cpu_sail.h

# The tree after distclean has only the files of the repository. Sail's SMT
# cache, the editor and OS files and the build products are gone. The *.json
# files (pockemul.json) stay: they are traces from outside, which no rule here
# can rebuild.
distclean: clean
	rm -rf sail_smt_cache work
	rm -f cpu_main.ml
	find . -path ./.git -prune -o \( -name .DS_Store -o -name '*.swp' -o -name '*~' \
		-o -name '*.o' -o -name '*.a' -o -name '*.so' \) -type f -exec rm -f {} +
