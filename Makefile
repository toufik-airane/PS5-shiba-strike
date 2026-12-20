# SPDX-License-Identifier: GPL-3.0-or-later
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra
SDL_CONFIG ?= sdl2-config
KIT ?= ../ps5-homebrew-starter/kit

GAME_SOURCES = game.c app.c scene.c art.c fleet.c terrain.c sound.c
GAME_HEADERS = game.h app.h art.h sound.h
ART = assets/pilot.png assets/expressions.png assets/crew.png assets/falcon.png assets/logo.png assets/sky.png

.PHONY: desktop test ps5

desktop: build/shibastrike

build/artwork.h: tools/pack_art.py $(ART) | build
	python3 tools/pack_art.py

build/shibastrike: desktop.c $(GAME_SOURCES) $(GAME_HEADERS) build/artwork.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Ibuild $$($(SDL_CONFIG) --cflags) \
		desktop.c $(GAME_SOURCES) $(LDFLAGS) $$($(SDL_CONFIG) --libs) $(LDLIBS) -o $@

test: build/game_test build/app_test build/sound_test
	./build/game_test
	./build/app_test
	./build/sound_test

build/app_test: tests/app_test.c game.c app.c sound.c game.h app.h sound.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -I. tests/app_test.c game.c app.c sound.c $(LDFLAGS) $(LDLIBS) -o $@

build/game_test: tests/game_test.c game.c game.h sound.c sound.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -I. tests/game_test.c game.c sound.c $(LDFLAGS) $(LDLIBS) -o $@

build/sound_test: tests/sound_test.c sound.c sound.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -I. tests/sound_test.c sound.c $(LDFLAGS) $(LDLIBS) -o $@

build:
	mkdir -p $@

# Apple Silicon: use GNU utilities, the host's C++ runtime and LLVM 18 for PS5.
ifeq ($(shell uname -s),Darwin)
PS5_CLANG ?= /opt/homebrew/opt/llvm@18/bin/clang
LLVM_CONFIG ?= /opt/homebrew/opt/llvm@18/bin/llvm-config
PS5_ENV = PATH=/opt/homebrew/opt/coreutils/libexec/gnubin:/opt/homebrew/opt/diffutils/libexec/gnubin:/opt/homebrew/bin:/usr/bin:/bin:/usr/sbin:/sbin:/usr/local/bin CXX=/usr/bin/clang++
PS5_TOOLS = --clang "$(PS5_CLANG)" --llvm-config "$(LLVM_CONFIG)"
endif

ps5: build/artwork.h
	$(PS5_ENV) python3 tools/build_native.py --kit "$(KIT)" $(PS5_TOOLS)
	$(PS5_ENV) python3 tools/build_native.py --source-zip
