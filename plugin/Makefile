# inferno.so: Inferno Flat animated inferno cursor plugin for Hyprland.
# Builds against the installed Hyprland headers (pkg-config hyprland).

CXX      ?= g++
PKGS      = hyprland pixman-1 libdrm
OPT      ?= -O2
# No -fvisibility=hidden: Hyprland globals are C++17 `inline` variables and must
# bind to the compositor's copies, not hidden per-plugin ones.
# -fno-gnu-unique: GNU-unique symbols would make glibc refuse to dlclose the
# plugin, so `hyprctl plugin unload` + load would keep running the old code.
CXXFLAGS += -std=c++2b -fPIC -fno-gnu-unique -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
            $(OPT) $(shell pkg-config --cflags $(PKGS))
# The inferno engine is hot math: build it fast. -ffast-math stays off the link
# line so crtfastmath.o (which flips FTZ/DAZ for the whole compositor) is never pulled in.
ENGINE_FLAGS = -O3 -march=native -ffast-math -fno-finite-math-only
LDFLAGS  += -shared -pthread
LDLIBS   += -lz

all: inferno.so

inferno.so: build/main.o build/Driver.o build/inferno.o
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/inferno.o: ../engine/inferno.cpp ../engine/inferno.hpp | build
	$(CXX) $(CXXFLAGS) $(ENGINE_FLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build inferno.so

.PHONY: all clean

-include build/*.d
