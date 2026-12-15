#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
#

# The flat-bus LH5801 model that src/ucsim/lh5801_model.c steps: uCsim
# (../ucsim5801) and the test runner. This Makefile and uCsim's Makefile.in
# include this file, so both build the same model.
#
# LH5801_SAIL_TOP       top file, relative to this directory
# LH5801_SAIL_PRESERVE  functions that lh5801_model.c calls. Nothing in the
#                       model calls them, so Sail drops them without
#                       --c-preserve.

LH5801_SAIL_TOP := src/sail/lh5801.sail
LH5801_SAIL_PRESERVE := fetch_decode_execute model_reg_get model_reg_set model_reset
LH5801_SAIL_PRESERVE_FLAGS := $(foreach f,$(LH5801_SAIL_PRESERVE),--c-preserve $(f))
