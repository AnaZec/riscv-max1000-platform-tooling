CROSS_COMPILE ?= riscv32-unknown-elf-

CC := $(CROSS_COMPILE)gcc
CXX := $(CROSS_COMPILE)g++
OBJCOPY := $(CROSS_COMPILE)objcopy

ARCH_FLAGS := -march=rv32i_zmmul -mabi=ilp32
BUILD_DIR := build
LINKER_SCRIPT := firmware/bram_sdram.lds
OBJECTS := $(BUILD_DIR)/init.o $(BUILD_DIR)/test_leds.o
ELF := $(BUILD_DIR)/test_leds.elf
BIN := $(BUILD_DIR)/test_leds.bin
MAP := $(BUILD_DIR)/test_leds.map

.DELETE_ON_ERROR:
.PHONY: all clean

all: $(BIN)

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/init.o: firmware/init.S Makefile | $(BUILD_DIR)
	"$(CC)" $(ARCH_FLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/test_leds.o: firmware/examples/test_leds.cpp Makefile | $(BUILD_DIR)
	"$(CXX)" -std=c++17 $(ARCH_FLAGS) -ffreestanding -O2 -Wall -Wextra \
		-c "$<" -o "$@"

$(ELF): $(OBJECTS) $(LINKER_SCRIPT) Makefile
	"$(CXX)" $(ARCH_FLAGS) -nostdlib -T "$(LINKER_SCRIPT)" \
		-Wl,-Map,"$(MAP)" $(OBJECTS) -o "$@"

$(BIN): $(ELF)
	"$(OBJCOPY)" -O binary "$<" "$@"

clean:
	rm -f -- $(OBJECTS) "$(ELF)" "$(BIN)" "$(MAP)"
