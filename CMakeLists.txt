cmake_minimum_required(VERSION 3.19)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} HYPRCALC_VERSION)

add_compile_definitions(HYPRCALC_VERSION="${HYPRCALC_VERSION}")

project(
  hyprcalc
  VERSION ${HYPRCALC_VERSION}
  DESCRIPTION "A calculator for Wayland compositors")

include(CTest)
include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(
  deps
  REQUIRED
  IMPORTED_TARGET
  hyprtoolkit>=0.8.0
  hyprutils>=0.14.4
  libqalculate
  libdrm
  pixman-1
  xkbcommon)

set(CMAKE_CXX_STANDARD 23)
add_compile_options(
  -Wall
  -Wextra
  -Wno-unused-parameter
  -Wno-unused-value
  -Wno-missing-field-initializers
  -Wpedantic)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)
  message(STATUS "Configuring hyprcalc in Debug")
  add_compile_definitions(HYPRCALC_DEBUG)
  set(BUILD_TESTING ON)
else()
  add_compile_options(-O3)
  message(STATUS "Configuring hyprcalc in Release")
  set(BUILD_TESTING OFF)
endif()

file(GLOB_RECURSE SRCFILES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(hyprcalc ${SRCFILES})

target_link_libraries(hyprcalc PkgConfig::deps)

# Tests
if(BUILD_TESTING)
  enable_testing()

  find_package(GTest CONFIG REQUIRED)
  include(GoogleTest)

  file(GLOB_RECURSE TESTFILES CONFIGURE_DEPENDS "tests/*.cpp")
  list(FILTER SRCFILES EXCLUDE REGEX "src/main.cpp$")

  if(TESTFILES)
    add_executable(hyprcalc_tests ${TESTFILES} ${SRCFILES})
    target_include_directories(hyprcalc_tests PRIVATE "./src")
    target_link_libraries(hyprcalc_tests PRIVATE GTest::gtest_main PkgConfig::deps)

    gtest_discover_tests(hyprcalc_tests)
  endif()
endif()

install(
  FILES contrib/hyprcalc.desktop
  DESTINATION "share/applications")

install(TARGETS hyprcalc)
