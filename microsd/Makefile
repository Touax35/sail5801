# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky
#
# Builds microsd1500.rom with as5801 and aslink of ASLH5801 (asxmak). The ROM
# is in the repository, so this is only needed after a change of the sources.
#   make AS5801=/path/to/as5801 ASLINK=/path/to/aslink

AS5801 ?= as5801
ASLINK ?= aslink
SOURCES := $(wildcard *.asm *.inc)

microsd1500.rom: $(SOURCES) mkrom.py
	mkdir -p ../build/microsd
	cp $(SOURCES) ../build/microsd/
	cd ../build/microsd && $(AS5801) -l -o -s microsd1500.asm && $(ASLINK) -n -i microsd1500
	python3 mkrom.py ../build/microsd/microsd1500.hex $@
