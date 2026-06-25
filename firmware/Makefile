# Firmware build — cross-compiles to ARM Cortex-M.
# This is the "embedded CI" target: it produces a real .elf/.bin/.hex artifact
# and a memory-size report, all WITHOUT any physical hardware attached.

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

# -mcpu/-mthumb: target Cortex-M3.
# -ffunction-sections + --gc-sections: drop unused code to shrink the image.
CFLAGS  := -mcpu=cortex-m3 -mthumb -std=c11 -Wall -Wextra -Werror -Os -g \
           -ffunction-sections -fdata-sections -I../lib
# -nostartfiles: use OUR startup.c/vector table as entry (not newlib's crt0).
# --specs=nano.specs: link newlib-nano (small libc) for memcpy/memset, which GCC
#   emits from our copy/zero loops; libgcc (auto) supplies __aeabi_ldivmod for
#   the 64-bit divide in the filter. --specs=nosys.specs stubs out syscalls so
#   the link resolves even though we do no real I/O.
LDFLAGS := -nostartfiles --specs=nano.specs --specs=nosys.specs \
           -Tlinker.ld -Wl,--gc-sections -Wl,-Map=build/firmware.map

SRCS    := ../lib/sensor.c main.c startup.c
TARGET  := build/firmware

.PHONY: all
all: $(TARGET).bin $(TARGET).hex size

$(TARGET).elf: $(SRCS) linker.ld | build
	$(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

.PHONY: size
size: $(TARGET).elf
	$(SIZE) $<

build:
	mkdir -p build

.PHONY: clean
clean:
	rm -rf build
