# Host build — compiles and runs the unit tests on a normal PC / CI runner.
# This is the "software CI" target: fast, no special hardware toolchain needed.

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -Ilib -Itests
BUILD   := build

# --- Unit tests ------------------------------------------------------------
.PHONY: test
test: $(BUILD)/test_sensor
	./$(BUILD)/test_sensor

$(BUILD)/test_sensor: lib/sensor.c tests/test_sensor.c | $(BUILD)
	$(CC) $(CFLAGS) $^ -o $@

# --- Coverage (gcov/lcov) --------------------------------------------------
.PHONY: coverage
coverage: CFLAGS += --coverage -O0 -g
coverage: clean test
	@echo "Coverage data written next to the objects (*.gcda)."

# --- Sanitizers: catches undefined behaviour / memory bugs the MCU can't ---
.PHONY: asan
asan: CFLAGS += -fsanitize=address,undefined -g -O1
asan: clean test

# --- Style check (used by the lint job) ------------------------------------
.PHONY: format-check
format-check:
	clang-format --dry-run --Werror lib/*.c lib/*.h tests/*.c firmware/*.c

$(BUILD):
	mkdir -p $(BUILD)

.PHONY: clean
clean:
	rm -rf $(BUILD) *.gcda *.gcno lib/*.gcda lib/*.gcno tests/*.gcda tests/*.gcno
