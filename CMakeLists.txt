cmake_minimum_required(VERSION 3.16)
project(our_town VERSION 2.7.0 LANGUAGES CXX)

option(OT_BUILD_CLI "Build the terminal frontend" ON)
option(OT_BUILD_TESTS "Build automated tests" ON)
option(OT_BUILD_EXAMPLES "Build extension integration examples" OFF)
option(OT_ENABLE_SANITIZERS "Enable Address/UndefinedBehavior sanitizers" OFF)
option(OT_BUILD_X11_GUI "Build the optional experimental Linux/X11 graphical frontend" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(ot_target_defaults target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(OT_ENABLE_SANITIZERS)
      target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
      target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
  endif()
endfunction()

set(OT_CORE_SOURCES
  src/auth.cpp
  src/util.cpp
  src/audit.cpp
  src/extension.cpp
  src/resolver.cpp
  src/game_church.cpp
  src/game_combat.cpp
  src/game_compatibility.cpp
  src/game_core.cpp
  src/game_fire.cpp
  src/game_items.cpp
  src/game_movement.cpp
  src/game_report.cpp
  src/game_state.cpp
  src/scenario.cpp
)

add_library(ot_core STATIC ${OT_CORE_SOURCES})
add_library(OurTown::Core ALIAS ot_core)
set_target_properties(ot_core PROPERTIES EXPORT_NAME Core)
target_include_directories(ot_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
ot_target_defaults(ot_core)

set(OT_CLI_SOURCES
  src/terminal_audit.cpp
  src/terminal_check.cpp
  src/terminal_core.cpp
  src/terminal_execute.cpp
  src/terminal_help.cpp
  src/terminal_normalize.cpp
  src/terminal_report.cpp
  src/terminal_resolve.cpp
  src/terminal_run.cpp
  src/setup.cpp
)

add_library(ot_cli STATIC ${OT_CLI_SOURCES})
add_library(OurTown::Cli ALIAS ot_cli)
set_target_properties(ot_cli PROPERTIES EXPORT_NAME Cli)
target_include_directories(ot_cli PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ot_cli PUBLIC OurTown::Core)
ot_target_defaults(ot_cli)

if(UNIX AND OT_BUILD_X11_GUI)
  find_package(X11)
  if(X11_FOUND)
    add_library(ot_x11_gui STATIC src/gui_x11.cpp)
    target_include_directories(ot_x11_gui PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
    target_link_libraries(ot_x11_gui PUBLIC X11::X11)
    ot_target_defaults(ot_x11_gui)
  endif()
endif()

if(OT_BUILD_CLI)
  add_executable(our_town src/main.cpp tests/self_test.cpp)
  target_link_libraries(our_town PRIVATE OurTown::Cli)
  if(TARGET ot_x11_gui)
    target_link_libraries(our_town PRIVATE ot_x11_gui)
    target_compile_definitions(our_town PRIVATE OT_HAS_X11_GUI=1)
  endif()
  ot_target_defaults(our_town)
endif()

if(OT_BUILD_TESTS)
  enable_testing()
  add_executable(our_town_tests tests/test_main.cpp tests/self_test.cpp)
  target_link_libraries(our_town_tests PRIVATE OurTown::Cli)
  ot_target_defaults(our_town_tests)
  add_test(NAME our_town.self_test COMMAND our_town_tests)
  if(OT_BUILD_CLI)
    add_test(NAME our_town.gui_fallback
      COMMAND our_town --gui on --scenario ${CMAKE_CURRENT_SOURCE_DIR}/scenario_template.otmap)
    set_tests_properties(our_town.gui_fallback PROPERTIES
      PASS_REGULAR_EXPRESSION "Our Town C\\+\\+ Terminal")
  endif()
endif()

option(OT_BUILD_BOARD "Build the local tabletop referee" ON)
if(OT_BUILD_BOARD)
  add_executable(our_town_board web/board.cpp)
  target_link_libraries(our_town_board PRIVATE OurTown::Cli)
  ot_target_defaults(our_town_board)
endif()

if(OT_BUILD_EXAMPLES)
  add_executable(our_town_bless_example examples/bless_extension.cpp)
  target_link_libraries(our_town_bless_example PRIVATE OurTown::Cli)
  ot_target_defaults(our_town_bless_example)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS ot_core ot_cli EXPORT OurTownTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT OurTownTargets NAMESPACE OurTown:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OurTown)
configure_package_config_file(cmake/OurTownConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/OurTownConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OurTown
)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/OurTownConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/OurTownConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/OurTownConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OurTown
)
