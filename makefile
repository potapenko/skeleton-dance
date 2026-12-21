.NOTPARALLEL:
CXX ?= c++
PYTHON ?= python3
BUILD ?= build
FILM = films/skeleton-dance
FLAGS = -std=c++17 -O2 -Wall -Wextra -Werror
LIBS = $(shell pkg-config --libs --cflags cairo)
HEADERS = $(wildcard $(FILM)/*.hpp engine/*.hpp core/*.hpp)
OWL = $(FILM)/units/owl
OWL_HEADERS = $(wildcard $(OWL)/*.hpp engine/*.hpp core/*.hpp)

.PHONY: all check checks still movie owl owl-still
all: $(BUILD)/cats

$(BUILD):
	mkdir -p "$@"

$(BUILD)/cats: $(FILM)/main.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

$(BUILD)/test: tests/cats.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

$(BUILD)/owl: $(OWL)/main.cpp $(OWL_HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

$(BUILD)/owl-test: tests/owl.cpp $(OWL_HEADERS) | $(BUILD)
	$(CXX) $(FLAGS) $< $(LIBS) -o "$@"

check: $(BUILD)/test $(BUILD)/owl-test
	"$(BUILD)/test"
	"$(BUILD)/owl-test"

checks: check
	"$(PYTHON)" -B tests/test-editorial.py

still: $(BUILD)/cats
	"$(BUILD)/cats" --start 128 --height 1080 --png "$(BUILD)/profile.png"

movie: $(BUILD)/cats
	"$(PYTHON)" -B sample.py "$(BUILD)"

owl: $(BUILD)/owl
	"$(PYTHON)" -B sample.py "$(BUILD)" owl

owl-still: $(BUILD)/owl
	"$(BUILD)/owl" --start 400 --height 1080 --png "$(BUILD)/ruffle.png"
