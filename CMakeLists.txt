# =============================================================================
# CMake build for the HOST side (software CI) — the alternative to ./Makefile.
#
# Compare the two:
#   Make:  make test
#   CMake: cmake -S . -B build-cmake && cmake --build build-cmake \
#          && ctest --test-dir build-cmake --output-on-failure
#
# What CMake buys you over the plain Makefile: cross-platform generation
# (Ninja/VS/Xcode), ctest, easy options below, and compile_commands.json for
# clang-tidy/clangd/IDEs.
# =============================================================================
cmake_minimum_required(VERSION 3.16)
project(cicd_sensor C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Emit compile_commands.json (consumed by clangd, clang-tidy, IDEs).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Toggle extra analysis at configure time, e.g. -DENABLE_SANITIZERS=ON.
option(ENABLE_COVERAGE   "Instrument for gcov/lcov coverage" OFF)
option(ENABLE_SANITIZERS "Build tests with ASan + UBSan"     OFF)

# --- The portable logic, as a reusable library target. ---------------------
add_library(sensor lib/sensor.c)
target_include_directories(sensor PUBLIC lib)
target_compile_options(sensor PRIVATE -Wall -Wextra -Werror)

# --- Unit tests, registered with CTest. ------------------------------------
enable_testing()
add_executable(test_sensor tests/test_sensor.c)
target_include_directories(test_sensor PRIVATE tests)
target_link_libraries(test_sensor PRIVATE sensor)
target_compile_options(test_sensor PRIVATE -Wall -Wextra -Werror)
add_test(NAME unit COMMAND test_sensor)

# --- Optional instrumentation (applied to both targets). -------------------
if(ENABLE_COVERAGE)
  foreach(t sensor test_sensor)
    target_compile_options(${t} PRIVATE --coverage -O0 -g)
  endforeach()
  target_link_options(test_sensor PRIVATE --coverage)
endif()

if(ENABLE_SANITIZERS)
  foreach(t sensor test_sensor)
    target_compile_options(${t} PRIVATE -fsanitize=address,undefined -g -O1)
  endforeach()
  target_link_options(test_sensor PRIVATE -fsanitize=address,undefined)
endif()
