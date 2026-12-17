# The exported example builds without access to the Nimera source tree.
USER_CC ?= clang
USER_LD ?= ld.lld
SDK_DIR ?= ..
BUILD_DIR ?= build

ARCH_FLAGS := --target=aarch64-none-elf -I$(SDK_DIR)/include
C_FLAGS := -std=c11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin \
	-mgeneral-regs-only -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables
RUNTIME := $(SDK_DIR)/runtime
OBJECTS := $(addprefix $(BUILD_DIR)/,start.o main.o gui.o font.o syscall.o)

.PHONY: all
all: $(BUILD_DIR)/example.elf

$(BUILD_DIR)/example.elf: $(OBJECTS) $(RUNTIME)/linker.ld
	$(USER_LD) -T $(RUNTIME)/linker.ld -m aarch64elf -e _start -z max-page-size=0x1000 -o $@ $(OBJECTS)

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)/.dir
	$(USER_CC) $(ARCH_FLAGS) $(C_FLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: $(RUNTIME)/%.c | $(BUILD_DIR)/.dir
	$(USER_CC) $(ARCH_FLAGS) $(C_FLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: $(RUNTIME)/%.S | $(BUILD_DIR)/.dir
	$(USER_CC) $(ARCH_FLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/.dir:
	mkdir -p "$(@D)"
	touch "$@"

-include $(OBJECTS:.o=.d)
