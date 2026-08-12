CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
INCLUDES := -Iinclude

CORE_SOURCES := src/auth.cpp src/util.cpp src/audit.cpp src/extension.cpp src/resolver.cpp \
  src/game_combat.cpp src/game_compatibility.cpp src/game_core.cpp src/game_fire.cpp \
  src/game_items.cpp src/game_movement.cpp src/game_report.cpp src/game_state.cpp src/scenario.cpp
CLI_SOURCES := src/terminal_audit.cpp src/terminal_check.cpp src/terminal_core.cpp \
  src/terminal_execute.cpp src/terminal_help.cpp src/terminal_normalize.cpp \
  src/terminal_report.cpp src/terminal_resolve.cpp src/terminal_run.cpp src/setup.cpp
GUI_SOURCES := src/gui_x11.cpp
X11_HEADER := $(firstword $(wildcard /usr/include/X11/Xlib.h /usr/local/include/X11/Xlib.h))

ifneq ($(X11_HEADER),)
GUI_DEFINES := -DOT_HAS_X11_GUI
GUI_LINK := -lX11
else
GUI_SOURCES :=
GUI_DEFINES :=
GUI_LINK :=
endif

.PHONY: all test examples clean
all: our_town

our_town: $(CORE_SOURCES) $(CLI_SOURCES) $(GUI_SOURCES) tests/self_test.cpp src/main.cpp
	$(CXX) $(CXXFLAGS) $(GUI_DEFINES) $(INCLUDES) $^ $(GUI_LINK) -o $@

our_town_tests: $(CORE_SOURCES) $(CLI_SOURCES) tests/self_test.cpp tests/test_main.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

test: our_town_tests
	./our_town_tests

examples: our_town_bless_example

our_town_bless_example: $(CORE_SOURCES) $(CLI_SOURCES) examples/bless_extension.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

clean:
	rm -f our_town our_town_tests our_town_bless_example
