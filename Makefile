#
#SPDX-License-Identifier: GPL-3.0-or-later
#
#Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
#

#==============
# Includes
#==============

#==============
# Make variables
#==============

PROJECT_DIR := $(shell pwd)
ROM_FILE := ${PROJECT_DIR}/etc/PC-1500.ROM

# The sail compiler expects that SAIL_DIR is set in the environment.
#   The sh env var, SAIL_DIR, is set and exported using the make
#   variable, SAIL_DIR. I hope this is not too confusing.
SAIL_DIR := $(shell opam var sail:share)
SAIL := $(shell opam var sail:bin)/sail
SAIL_OUTFILE := cpu_sail
SAIL_FLAGS := -c --c-no-main --c-include cpu_rts.h -o ${SAIL_OUTFILE}
#SAIL_SRC ?= src/sail/list.sail
SAIL_SRC ?= src/sail/cpu.sail

SDL_FLAGS := $(shell pkg-config --cflags --libs sdl3)

# cpu_sail.c is the file that sail generates as output from the
#   sail compilation process. It will be compiled with
#   other C code to generate an executable
# ${SAIL_DIR}/lib/*.c is a set of C code used for interaction
#   with the programming environment. It also provides
#   functionality that cannot be natively supported by sail.
#
C_SRC := cpu_sail.c ${PROJECT_DIR}/src/c/*.c ${SAIL_DIR}/lib/*.c
CC := gcc
BREW_CCFLAGS := -I$(shell brew --prefix)/include -L$(shell brew --prefix)/lib
# SAIL produces code with switch with only one case and no default, so "-Wno-switch" 
SAIL_CCFLAGS := -Wno-switch -I ${SAIL_DIR}/lib -lgmp -lz 
CCFLAGS := ${BREW_CCFLAGS} ${SAIL_CCFLAGS} ${SDL_FLAGS} -I ${PROJECT_DIR}/src/c -I ${PROJECT_DIR}/.

#==============
# Targets and Rules
#==============
all: run

list: SAIL_SRC := src/sail/list.sail
list: run


build: cpu_sail

install:

run: cpu_sail
	./cpu_sail -b 0xC000,${ROM_FILE}

cpu_sail: cpu_sail.c
	gcc ${C_SRC} ${CCFLAGS} -o $@

# In the following rule, the environment variable, SAIL_DIR, must be
# set in order for the sail compilation step to work correctly.
cpu_sail.c: ${SAIL_SRC}
	SAIL_DIR=${SAIL_DIR} ; export SAIL_DIR ; \
	${SAIL} ${SAIL_FLAGS} ${SAIL_SRC}

# clean: cleans only local artifacts
clean:
	rm -f cpu_sail cpu_sail.c cpu_sail.h cpu_main.ml

# Cleans local artifacts and the install location
clean_all:
