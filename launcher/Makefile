# Amiga, the launcher of UAE.TTP - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: GPL-2.0-or-later
#   make    AMIGA.PRG, with spcc and spasm from the spasm project (SPASM=...)        make test    on the simulated Atari
SPASM  ?= ../../spasm
PYTHON ?= python3
BIN     = $(abspath $(SPASM))/bin
LIB     = $(abspath $(SPASM))/lib
SRC     = $(wildcard *.C *.FRM *.IMG) CONFIG.H AMIGA.PRJ

all: AMIGA.PRG
AMIGA.PRG: $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	$(BIN)/spform "-L$(LIB)" AMIGA.PRJ
	$(BIN)/spcc -quiet -m68030 @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=32768 -align -Ftos -tos-flags=7 -o $@ BUILD.S
	@rm -f BUILD.S BUILD.RSP FORMS.S
	@ls -l $@
test: all
	EMU_CPU=68030 $(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" AMIGA.PRG
clean:
	rm -f AMIGA.PRG BUILD.S BUILD.RSP FORMS.S FORMS.H EXPORTS.H
.PHONY: all test clean
