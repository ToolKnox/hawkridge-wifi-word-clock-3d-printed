# Host unit tests for the WWClock firmware (no hardware needed). Run: make -C firmware/host-tests
CXX ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Werror -Wno-unused-variable -Wno-unused-const-variable -Wno-parentheses -I../WWClock
BUILD ?= ./build

all: test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_core: test_core.cpp ../WWClock/wordclock_core.h | $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/test_words_en: test_words.cpp ../WWClock/EN9x9.h ../WWClock/EN.h ../WWClock/wordclock_core.h | $(BUILD)
	$(CXX) $(CXXFLAGS) -DLANG_EN $< -o $@

$(BUILD)/test_words_nl: test_words.cpp ../WWClock/NL9x9.h ../WWClock/NL.h ../WWClock/wordclock_core.h | $(BUILD)
	$(CXX) $(CXXFLAGS) -DLANG_NL $< -o $@

test: $(BUILD)/test_core $(BUILD)/test_words_en $(BUILD)/test_words_nl
	$(BUILD)/test_core
	$(BUILD)/test_words_en
	$(BUILD)/test_words_nl

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
