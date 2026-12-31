CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
INCLUDES := -Iinclude
DEPFLAGS := -MMD -MP
BUILD_DIR := build/make

CORE_SOURCES := src/auth.cpp src/util.cpp src/audit.cpp src/extension.cpp src/resolver.cpp \
  src/game_church.cpp src/game_combat.cpp src/game_compatibility.cpp src/game_core.cpp src/game_fire.cpp \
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

CORE_OBJECTS := $(CORE_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
CLI_OBJECTS := $(CLI_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
GUI_OBJECTS := $(GUI_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
SELF_TEST_OBJECT := $(BUILD_DIR)/tests/self_test.o
TEST_MAIN_OBJECT := $(BUILD_DIR)/tests/test_main.o
MAIN_OBJECT := $(BUILD_DIR)/src/main.o
BLESS_EXAMPLE_OBJECT := $(BUILD_DIR)/examples/bless_extension.o
OBJECTS := $(CORE_OBJECTS) $(CLI_OBJECTS) $(GUI_OBJECTS) $(SELF_TEST_OBJECT) $(TEST_MAIN_OBJECT) $(MAIN_OBJECT) $(BLESS_EXAMPLE_OBJECT)
DEPS := $(OBJECTS:.o=.d)

.PHONY: all test examples clean
all: our_town

our_town: $(CORE_OBJECTS) $(CLI_OBJECTS) $(GUI_OBJECTS) $(SELF_TEST_OBJECT) $(MAIN_OBJECT)
	$(CXX) $(CXXFLAGS) $^ $(GUI_LINK) -o $@

our_town_tests: $(CORE_OBJECTS) $(CLI_OBJECTS) $(SELF_TEST_OBJECT) $(TEST_MAIN_OBJECT)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) $(GUI_DEFINES) $(INCLUDES) -c $< -o $@

test: our_town_tests
	./our_town_tests

examples: our_town_bless_example

our_town_bless_example: $(CORE_OBJECTS) $(CLI_OBJECTS) $(BLESS_EXAMPLE_OBJECT)
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -rf $(BUILD_DIR)
	rm -f our_town our_town_tests our_town_bless_example

-include $(DEPS)

.PHONY: board
board: build/our_town_board

build/our_town_board: $(CORE_OBJECTS) $(CLI_OBJECTS) $(BUILD_DIR)/web/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@

-include $(BUILD_DIR)/web/board.d
