.NOTPARALLEL:
CXX ?= c++
PYTHON ?= python3
BUILD ?= build
FILM = films/skeleton-dance
FLAGS = -std=c++17 -O2 -Wall -Wextra -Werror
LIBS = $(shell pkg-config --libs --cflags cairo)
HEADERS = $(wildcard $(FILM)/*.hpp engine/*.hpp core/*.hpp)

.PHONY: all check checks still movie
all: $(BUILD)/cats

$(BUILD):
	mkdir -p "$@"

$(BUILD)/cats: $(FILM)/main.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

$(BUILD)/test: tests/cats.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

check: $(BUILD)/test
	"$(BUILD)/test"

checks: check
	"$(PYTHON)" -B tests/test-editorial.py

still: $(BUILD)/cats
	"$(BUILD)/cats" --start 128 --height 1080 --png "$(BUILD)/profile.png"

movie: $(BUILD)/cats
	"$(PYTHON)" -B sample.py "$(BUILD)"
