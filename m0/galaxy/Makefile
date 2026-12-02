# M0 test ROM 2: walking a generated galaxy. `make` builds build/galaxy.bin;
# `make check` walks it headless and saves screenshots; `make model` prints
# the galaxy as tools/galaxy.py makes it.

DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: build/galaxy.bin

build/tables.inc: tools/tables.py
	@mkdir -p build
	python3 tools/tables.py $@

build/galaxy.bin: src/galaxy.asm build/tables.inc
	dasm src/galaxy.asm -Isrc -Ibuild -I$(DASM_INC) -f3 -v0 -obuild/galaxy.bin -lbuild/galaxy.lst -sbuild/galaxy.sym

check: build/galaxy.bin
	$(CHECK) build/galaxy.bin --frames 900 --tap right@30 --tap fire@40 --tap left@400 --tap fire@410 --watch reg:2,qx,qy --shots 20,200,390,770,890

model:
	python3 tools/galaxy.py

.PHONY: all check model
