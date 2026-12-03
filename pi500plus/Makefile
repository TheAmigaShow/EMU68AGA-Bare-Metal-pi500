CROSS ?= aarch64-none-elf-
CC := $(CROSS)gcc
CORE := ../machine/core
BUILD := ../build/pi500plus-kernel
CFLAGS := -O2 -mcpu=cortex-a76 -mstrict-align -ffreestanding \
          -fno-builtin -fno-pie -fno-stack-protector -fno-unwind-tables \
          -ffunction-sections -fdata-sections -DPI500PLUS_BRINGUP -I$(CORE)/include
OBJECTS := $(addprefix $(BUILD)/,start.o board.o memory.o pattern.o custom.o audio.o blitter.o copper.o disk.o playfield.o sprites.o)
vpath %.c $(CORE)/src

all: $(BUILD)/kernel_2712.img
$(BUILD):
	mkdir -p $@
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
$(BUILD)/start.o: start.S | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/kernel.elf: $(OBJECTS) layout.ld
	$(CROSS)ld --gc-sections -T layout.ld -o $@ $(OBJECTS)
$(BUILD)/kernel_2712.img: $(BUILD)/kernel.elf
	$(CROSS)objcopy -O binary $< $@
-include $(OBJECTS:.o=.d)
