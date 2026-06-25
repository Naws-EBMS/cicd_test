# =============================================================================
# CMake build for the FIRMWARE (embedded CI) — the alternative to firmware/Makefile.
# Configure it WITH the ARM toolchain file (see cmake/arm-none-eabi.cmake):
#
#   cmake -S firmware -B firmware/build-cmake \
#         -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-none-eabi.cmake"
#   cmake --build firmware/build-cmake
#
# It is a separate project root so the host build and the cross build never
# fight over CMake's (configure-time, global) choice of compiler.
# =============================================================================
cmake_minimum_required(VERSION 3.16)
project(firmware C ASM)

set(CMAKE_C_STANDARD 11)

set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld)

# Reuse the SAME portable logic the host tests use — one source of truth.
add_executable(firmware.elf
  main.c
  startup.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../lib/sensor.c)

target_include_directories(firmware.elf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../lib)
target_compile_options(firmware.elf PRIVATE
  -Wall -Wextra -Werror -Os -g -ffunction-sections -fdata-sections)

# Same link recipe as the Makefile: our startup, newlib-nano, our linker script,
# dead-code stripping, and a map file. (See firmware/Makefile for the why.)
target_link_options(firmware.elf PRIVATE
  -nostartfiles --specs=nano.specs --specs=nosys.specs
  -T${LINKER_SCRIPT}
  -Wl,--gc-sections
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/firmware.map)

# Rebuild the .elf if the linker script changes.
set_target_properties(firmware.elf PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})

# Post-build: produce flashable images and print the size report.
add_custom_command(TARGET firmware.elf POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O binary firmware.elf firmware.bin
  COMMAND ${CMAKE_OBJCOPY} -O ihex   firmware.elf firmware.hex
  COMMAND ${CMAKE_SIZE} firmware.elf
  COMMENT "Creating firmware.bin / firmware.hex and reporting size")
