# Agar. `make` builds the cartridge, `make test` checks it and the
# Python rules, `make run` plays it in Stella, `make play` the Python version.
# The framework is the lab kit, copied into kit/: see kit/KIT.md.

NAME     := agar
KIT      := kit
ROM      := build/$(NAME).bin
CARD     := build/$(NAME)-card.bin
GEN      := build/gen
DASM_INC := $(shell dirname $$(dirname $$(readlink -f $$(which dasm))))/machines/atari2600
PY       := PYTHONDONTWRITEBYTECODE=1 python3
SRC      := $(wildcard src/*.asm src/*.inc src/rooms/*.inc $(KIT)/src/*.inc)
KITGEN   := $(GEN)/font.inc $(GEN)/dither.inc $(GEN)/squares.inc
OURGEN   := $(GEN)/jar_tables.inc $(GEN)/engine_tables.inc $(GEN)/care_tables.inc $(GEN)/mites_tables.inc $(GEN)/card.inc $(GEN)/shelf_tables.inc $(GEN)/arena_rows_tables.inc $(GEN)/arena_jobs_tables.inc $(GEN)/arena_tools_tables.inc $(GEN)/arena_tables.inc $(GEN)/lab_tables.inc
DASM      = dasm src/main.asm -Isrc -I$(KIT)/src -I$(GEN) -I$(DASM_INC) -f3 -v0

all: $(ROM)

$(GEN)/font.inc: $(KIT)/tools/make_font.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_font.py $@
$(GEN)/dither.inc: $(KIT)/tools/make_dither.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_dither.py $@
$(GEN)/squares.inc: $(KIT)/tools/make_squares.py
	@mkdir -p $(GEN)
	$(PY) $(KIT)/tools/make_squares.py $@
$(GEN)/jar_tables.inc: tools/make_tables.py sims/moss_model.py sims/mites_model.py sims/arena_cart.py sims/lab_cart.py
	$(PY) tools/make_tables.py $(GEN)
$(GEN)/card.inc $(GEN)/engine_tables.inc $(GEN)/care_tables.inc $(GEN)/mites_tables.inc $(GEN)/shelf_tables.inc $(GEN)/arena_rows_tables.inc $(GEN)/arena_jobs_tables.inc $(GEN)/arena_tools_tables.inc $(GEN)/arena_tables.inc $(GEN)/lab_tables.inc: $(GEN)/jar_tables.inc

# The ROM must be exactly 32K: 16 slices of 2K.
define CHECK_SIZE
	@size=$$(wc -c < $@); if [ $$size -ne 32768 ]; then echo "FAIL: $@ is $$size bytes, not 32768"; rm $@; exit 1; fi
endef
$(ROM): $(SRC) $(KITGEN) $(OURGEN)
	$(DASM) -o$@ -lbuild/$(NAME).lst -sbuild/$(NAME).sym
	$(CHECK_SIZE)
# The test card ROM: the jar full of noise, for checking the picture dot for dot.
$(CARD): $(SRC) $(KITGEN) $(OURGEN)
	$(DASM) -DTESTCARD=1 -o$@ -lbuild/$(NAME)-card.lst -sbuild/$(NAME)-card.sym
	$(CHECK_SIZE)

test: $(ROM) $(CARD)
	$(PY) $(KIT)/tools/vendor.py --check .
	cd sims && $(PY) test_model.py
	@if command -v node >/dev/null; then node sims/test_arena.js; else echo "SKIPPED: sims/test_arena.js needs Node"; fi
	cd sims && $(PY) test_arena_cart.py
	cd sims && $(PY) test_lab_cart.py
	$(PY) tests/test_jar.py
	$(PY) tests/test_engine.py
	$(PY) tests/test_mites.py
	$(PY) tests/test_arena.py
	$(PY) tests/test_lab.py
	$(PY) tests/test_picture.py

run: $(ROM)
	@echo "Keys in Stella: arrows the stick, Space fire. On the shelf, left and right choose a bottle, fire pours it, down for the settings. In the jar, push down past the floor to choose a tool. F2 a new jar, F1 back to the shelf (Fn on a Mac laptop)."
	stella -bs 3E $(ROM)

play:
	cd sims && python3 play.py

clean:
	rm -rf build

.PHONY: all test run play clean
