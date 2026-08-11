CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
INCLUDES := -Iinclude

CORE_SOURCES := src/util.cpp src/audit.cpp src/extension.cpp src/resolver.cpp \
  src/game_combat.cpp src/game_compatibility.cpp src/game_core.cpp src/game_fire.cpp \
  src/game_items.cpp src/game_movement.cpp src/game_report.cpp src/game_state.cpp src/scenario.cpp
CLI_SOURCES := src/terminal_audit.cpp src/terminal_check.cpp src/terminal_core.cpp \
  src/terminal_execute.cpp src/terminal_help.cpp src/terminal_normalize.cpp \
  src/terminal_report.cpp src/terminal_resolve.cpp src/terminal_run.cpp src/setup.cpp

.PHONY: all test examples clean
all: our_town

our_town: $(CORE_SOURCES) $(CLI_SOURCES) tests/self_test.cpp src/main.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

our_town_tests: $(CORE_SOURCES) $(CLI_SOURCES) tests/self_test.cpp tests/test_main.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

test: our_town_tests
	./our_town_tests

examples: our_town_bless_example

our_town_bless_example: $(CORE_SOURCES) $(CLI_SOURCES) examples/bless_extension.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

clean:
	rm -f our_town our_town_tests our_town_bless_example
