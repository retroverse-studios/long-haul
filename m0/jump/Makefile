# M0 test ROM 1: the jump. `make` builds build/jump.bin; `make check` runs
# it headless for 600 frames with a press of fire, and saves screenshots.

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: build/jump.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/jump.bin: src/jump.asm build/tables.inc
	dasm src/jump.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/jump.bin -lbuild/jump.lst -sbuild/jump.sym

check: build/jump.bin
	$(CHECK) build/jump.bin --frames 600 --tap fire@60 --sound --shots 40,100,140,200,250,300,330,400,560

.PHONY: all check
