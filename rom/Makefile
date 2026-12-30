# Long Haul, the game cartridge. `make` builds it, `make test` drives it
# beside the model, `make check` runs it in the atari-2600 checker.

NAME     := longhaul
KIT      := ../kit
MODEL    := ../model
ROM      := build/$(NAME).bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := python3
SRC      := $(wildcard src/*.asm src/*.inc $(KIT)/src/*.inc)
TABLES   := $(GEN)/font.inc $(GEN)/galaxy_const.inc $(GEN)/galaxy_text.inc $(GEN)/q_tables.inc $(GEN)/market_tables.inc $(GEN)/orbit_tables.inc $(GEN)/port_pic1.inc $(GEN)/port_pic2.inc $(GEN)/card_pic.inc $(GEN)/scene_pic1.inc $(GEN)/scene_pic2.inc $(GEN)/title_pic.inc $(GEN)/jobs_tables.inc $(GEN)/news_tables.inc $(GEN)/rings_tables.inc $(GEN)/how_pic.inc $(GEN)/report_tables.inc
SLICES   := 32
CHECK    := node $(HOME)/.claude/skills/atari-2600/scripts/check.mjs

all: $(ROM)

$(GEN)/font.inc: $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_font.py $@

$(GEN)/galaxy_const.inc: tools/galaxy.py $(MODEL)/galaxy.py $(MODEL)/game.py $(MODEL)/rng.py
	@mkdir -p $(GEN)
	$(PY) tools/galaxy.py $@ $(GEN)/galaxy_text.inc

$(GEN)/galaxy_text.inc: $(GEN)/galaxy_const.inc

$(GEN)/q_tables.inc: tools/tables.py
	@mkdir -p $(GEN)
	$(PY) tools/tables.py $@

$(GEN)/market_tables.inc: tools/market.py $(MODEL)/market.py $(MODEL)/galaxy.py
	@mkdir -p $(GEN)
	$(PY) tools/market.py $@

$(GEN)/news_tables.inc: tools/news.py $(MODEL)/galaxy.py $(MODEL)/game.py $(MODEL)/market.py
	@mkdir -p $(GEN)
	$(PY) tools/news.py $@

$(GEN)/jobs_tables.inc: tools/jobs.py $(MODEL)/galaxy.py $(MODEL)/market.py
	@mkdir -p $(GEN)
	$(PY) tools/jobs.py $@

$(GEN)/port_pic1.inc: tools/port_pic.py
	@mkdir -p $(GEN)
	$(PY) tools/port_pic.py $@ $(GEN)/port_pic2.inc

$(GEN)/port_pic2.inc: $(GEN)/port_pic1.inc

$(GEN)/card_pic.inc: tools/card_pic.py
	@mkdir -p $(GEN)
	$(PY) tools/card_pic.py $@

$(GEN)/scene_pic1.inc: tools/scene_pic.py
	@mkdir -p $(GEN)
	$(PY) tools/scene_pic.py $@ $(GEN)/scene_pic2.inc

$(GEN)/scene_pic2.inc: $(GEN)/scene_pic1.inc

$(GEN)/title_pic.inc: tools/title_pic.py
	@mkdir -p $(GEN)
	$(PY) tools/title_pic.py $@

$(GEN)/orbit_tables.inc: tools/orbit.py
	@mkdir -p $(GEN)
	$(PY) tools/orbit.py $@

$(GEN)/rings_tables.inc: tools/rings.py
	@mkdir -p $(GEN)
	$(PY) tools/rings.py $@

$(GEN)/how_pic.inc: tools/how.py tools/qr.py words/how.txt $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) tools/how.py $@

$(GEN)/report_tables.inc: tools/send.py tools/report.py tools/qr.py $(MODEL)/market.py
	@mkdir -p $(GEN)
	$(PY) tools/send.py $@

$(ROM): $(SRC) $(TABLES)
	dasm src/main.asm -Isrc -I$(KIT)/src -I$(GEN) -I$(DASM_INC) -f3 -v0 -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	@size=$$(wc -c < $@); want=$$(( $(SLICES) * 2048 )); if [ $$size -ne $$want ]; then echo "FAIL: ROM is $$size bytes, not $$want"; exit 1; fi

test: $(ROM)
	$(PY) tests/test_random_ram.py
	$(PY) tests/test_galaxy.py
	$(PY) tests/test_game.py
	$(PY) tests/test_warp.py
	$(PY) tests/test_picture.py
	$(PY) tests/test_market.py
	$(PY) tests/test_port.py
	$(PY) tests/test_jobs.py
	$(PY) tests/test_news.py
	$(PY) tests/test_multiseed.py
	$(PY) tests/test_pass3.py
	$(PY) tests/test_how.py
	$(PY) tools/report.py check
	$(PY) tests/test_report.py
	$(PY) tests/test_diplomat.py
	$(PY) tests/test_m5.py
	$(PY) tests/test_m6.py
	$(PY) tests/test_m7.py

check: $(ROM)
	$(CHECK) $(ROM) --cart 3E --frames 900 --shots 120,400,800

# The cartridge for the landing page's player (site/long-haul.bin).
site: $(ROM)
	cp $(ROM) ../site/long-haul.bin

.PHONY: all test check site
