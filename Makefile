# Inferno Flat: engine + offline preview/export tool. The Hyprland plugin has its
# own Makefile in plugin/. Nothing is pre-rendered: the engine draws every frame.

CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -ffast-math -fno-finite-math-only -g
CXXFLAGS += -std=c++23 -Wall -Wextra -Wno-missing-field-initializers

all: build/infpreview

build/infpreview: tools/preview.cpp tools/showcase.inc engine/inferno.cpp engine/inferno.hpp | build
	$(CXX) $(CXXFLAGS) -o $@ tools/preview.cpp engine/inferno.cpp -lz

build:
	mkdir -p build

clean:
	rm -rf build

# --- packaging ------------------------------------------------------------
install:            ## build, install and switch to it (Hyprland plugin + Xcursor theme)
	./install.sh

install-theme:      ## only the animated Xcursor theme (any desktop)
	./install.sh --theme-only

uninstall:          ## remove everything and restore the previous cursor
	./uninstall.sh

gifs: build/infpreview     ## re-render docs/demo.gif and docs/gallery.gif
	TOOL=build/infpreview TITLE="Inferno Flat" tools/make-gifs.sh

dist: build/infpreview     ## dist/InfernoFlat.tar.gz: the prebuilt Xcursor theme for releases
	rm -rf dist/tmp && mkdir -p dist/tmp
	for s in 24 32 48; do ./build/infpreview export dist/tmp/$$s --size $$s --frames 60 --fps 20; done
	python3 theme/build-xcursor.py dist/tmp/InfernoFlat dist/tmp/24:24 dist/tmp/32:32 dist/tmp/48:48
	tar -C dist/tmp -czf dist/InfernoFlat.tar.gz InfernoFlat
	rm -rf dist/tmp

.PHONY: all clean install install-theme uninstall gifs dist

