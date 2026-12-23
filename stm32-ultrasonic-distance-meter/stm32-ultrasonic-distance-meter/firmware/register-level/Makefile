# Compile-only check for the register-level firmware.
# Linking needs the startup file and linker script of an (empty) STM32CubeIDE
# project for the STM32F103C8Tx, so this Makefile stops at object files.
CC      := arm-none-eabi-gcc
CFLAGS  := -mcpu=cortex-m3 -mthumb -Os -std=c11 -Wall -Wextra -Wshadow \
           -ffunction-sections -fdata-sections -Iinc
SRC     := src/main.c src/lcd.c
OBJ     := $(patsubst src/%.c,build/%.o,$(SRC))

.PHONY: check clean
check: $(OBJ)
	@echo "Compile check passed: $(OBJ)"

build/%.o: src/%.c inc/regs.h inc/lcd.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build
