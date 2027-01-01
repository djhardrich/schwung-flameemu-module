# Override FLAME and SCHWUNG to build against existing checkouts.
FLAME ?= vendor/flame
SCHWUNG ?= build/deps/schwung
SCHWUNG_REV := cbad347cbbc36ab2856d7ed7c2321e85b470b89b
FW := $(FLAME)/fw/fireseq
API := $(SCHWUNG)/src/host/plugin_api_v1.h
CROSS ?= aarch64-linux-gnu-
CC := $(CROSS)gcc
OUT := dist/flameemu
CORE := draw store store2 steps play crash ctl uni compact remote hostm daw paint keys
SOURCES := src/plugin.c build/screens.c $(addprefix $(FW)/,$(addsuffix .c,$(CORE)))
CFLAGS := -std=gnu17 -O2 -Wall -fPIC -fvisibility=hidden -funsigned-char -fshort-enums \
          -ffunction-sections -fdata-sections -Ibuild -Isrc -I$(FW) -I$(SCHWUNG)/src

.PHONY: all clean test
all: dist/flameemu-module.tar.gz

FLAME_INPUTS := $(FW)/main.c $(FW)/screens.c $(FLAME)/emulator/src/emu.c
ifeq ($(FLAME),vendor/flame)
$(FLAME_INPUTS) &:
	git submodule update --init --depth 1 -- vendor/flame
endif

ifeq ($(SCHWUNG),build/deps/schwung)
$(API) $(SCHWUNG)/LICENSE &:
	git init -q $(SCHWUNG)
	git -C $(SCHWUNG) fetch -q --depth 1 https://github.com/charlesvestal/schwung.git $(SCHWUNG_REV)
	git -C $(SCHWUNG) checkout -q --detach FETCH_HEAD
endif

build/flame.inc build/screens.c &: src/prepare.py $(FLAME_INPUTS) $(API)
	mkdir -p build
	python3 $< $(FLAME) $(SCHWUNG) build/flame.inc

$(OUT)/dsp.so: build/flame.inc build/screens.c src/plugin.c src/surface.h src/midi.h src/help.h
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -shared -Wl,--no-undefined,--gc-sections -o $@ $(SOURCES) -lm
	$(CROSS)strip --strip-unneeded $@

dist/flameemu-module.tar.gz: $(OUT)/dsp.so src/module.json src/ui.js LICENSE README.md $(SCHWUNG)/LICENSE
	cp src/module.json src/ui.js LICENSE README.md $(OUT)/
	cp $(SCHWUNG)/LICENSE $(OUT)/LICENSE.schwung
	tar -C dist -czf $@ $(addprefix flameemu/,module.json ui.js dsp.so LICENSE LICENSE.schwung README.md)

build/host: tests/host.c $(API)
	mkdir -p build
	$(CC) -std=gnu17 -Wall -Wextra -O2 -I$(SCHWUNG)/src -o $@ $< -ldl

test: all build/host
	SCHWUNG=$(SCHWUNG) node tests/move.mjs

clean:
	rm -rf build/flame.inc build/screens.c build/host build/*.pbm $(OUT) dist/flameemu-module.tar.gz
