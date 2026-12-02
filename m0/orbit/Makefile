# M0 test ROM 3: a world beside text. `make` builds build/orbit.bin;
# `make check` runs it headless and saves a screenshot.

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: build/orbit.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/orbit.bin: src/orbit.asm build/tables.inc
	dasm src/orbit.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/orbit.bin -lbuild/orbit.lst -sbuild/orbit.sym

check: build/orbit.bin
	$(CHECK) build/orbit.bin --frames 120

.PHONY: all check
