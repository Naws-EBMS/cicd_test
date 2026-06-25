# =============================================================================
# CMake toolchain file for bare-metal ARM Cortex-M (arm-none-eabi).
#
# This is CMake's answer to "how do I cross-compile?". You pass it at CONFIGURE
# time and CMake uses these compilers/flags instead of the host's:
#
#   cmake -S firmware -B firmware/build-cmake \
#         -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-none-eabi.cmake"
#   cmake --build firmware/build-cmake
# =============================================================================

# "Generic" = no operating system (bare metal). This is what tells CMake we are
# cross-compiling and to skip host-specific assumptions.
set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# The cross toolchain executables.
set(CMAKE_C_COMPILER   arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY      arm-none-eabi-objcopy CACHE INTERNAL "")
set(CMAKE_SIZE         arm-none-eabi-size    CACHE INTERNAL "")

# CRITICAL: during its compiler check CMake tries to link a full executable. On
# bare metal that fails (no linker script yet), so tell it to test with a static
# library instead. This single line is the most common cross-compile gotcha.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# CPU/architecture flags must apply to BOTH compiling and linking.
set(CPU_FLAGS "-mcpu=cortex-m3 -mthumb")
set(CMAKE_C_FLAGS_INIT          "${CPU_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT        "${CPU_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${CPU_FLAGS}")

# Search for programs on the host, but headers/libraries only in the target
# sysroot — prevents accidentally picking up host libraries.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
