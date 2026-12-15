
CROSS ?=
CC := $(CROSS)gcc
CXX := $(CROSS)g++
LD := $(CROSS)ld
NASM ?= nasm

BUILD := build

CXXFLAGS := -m32 -march=i386 -ffreestanding -fno-exceptions -fno-rtti \
-fno-stack-protector -fno-pic -fno-pie -fno-builtin -nostdlib \
-O2 -Wall -Wextra -Ikernel/include -Iformats/A2FS/include

.PHONY: all clean image tools run

all: image tools

$(BUILD):
	mkdir -p $(BUILD)

# --------------------------------------------------
# Bootloader
# --------------------------------------------------

$(BUILD)/boot1.bin: bootloader/boot1.asm | $(BUILD)
	$(NASM) -f bin $< -o $@

$(BUILD)/stage2.bin: bootloader/stage2.asm | $(BUILD)
	$(NASM) -f bin $< -o $@
	@test "$$(wc -c < $@)" -le 4096
	truncate -s 4096 $@

# --------------------------------------------------
# Kernel entry
# --------------------------------------------------

$(BUILD)/entry.o: kernel/arch/entry.asm | $(BUILD)
	$(NASM) -f elf32 $< -o $@

# --------------------------------------------------
# Kernel components
# --------------------------------------------------

$(BUILD)/main.o: kernel/core/main.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/console.o: kernel/core/console.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/keyboard.o: drivers/keyboard.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/shell.o: system/shell/shell.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/a2fs.o: formats/A2FS/core/ondisk.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# --------------------------------------------------
# Storage subsystem
# --------------------------------------------------

$(BUILD)/block_device.o: kernel/drivers/storage/block_device.cpp kernel/drivers/storage/block_device.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/ata_pio.o: kernel/drivers/storage/ata_pio.cpp kernel/drivers/storage/ata_pio.hpp kernel/drivers/storage/block_device.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/storage_init.o: kernel/drivers/storage/storage_init.cpp kernel/drivers/storage/ata_pio.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/a2fs_driver.o: kernel/drivers/storage/a2fs.cpp kernel/drivers/storage/a2fs.hpp kernel/drivers/storage/block_device.hpp formats/A2FS/include/a2fs/ondisk.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# --------------------------------------------------
# Kernel binary
# --------------------------------------------------

$(BUILD)/kernel.bin: \
	$(BUILD)/entry.o \
	$(BUILD)/main.o \
	$(BUILD)/console.o \
	$(BUILD)/keyboard.o \
	$(BUILD)/shell.o \
	$(BUILD)/a2fs.o \
	$(BUILD)/block_device.o \
	$(BUILD)/ata_pio.o \
	$(BUILD)/storage_init.o \
	$(BUILD)/a2fs_driver.o \
	kernel/linker.ld
	$(LD) -m elf_i386 -T kernel/linker.ld --oformat binary \
	-o $@ $(filter %.o,$^)

	@test "$$(wc -c < $@)" -le 458752 || \
	(echo 'Kernel exceeds 448 KiB'; exit 1)

# --------------------------------------------------
# Image creation
# --------------------------------------------------

image: $(BUILD)/boot1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin
	dd if=/dev/zero of=$(BUILD)/SQUARE.img bs=512 count=2880 status=none
	dd if=$(BUILD)/boot1.bin of=$(BUILD)/SQUARE.img conv=notrunc status=none
	dd if=$(BUILD)/stage2.bin of=$(BUILD)/SQUARE.img bs=512 seek=1 conv=notrunc status=none
	dd if=$(BUILD)/kernel.bin of=$(BUILD)/SQUARE.img bs=512 seek=9 conv=notrunc status=none

# --------------------------------------------------
# A2FS tools
# --------------------------------------------------

tools:
	$(MAKE) -C formats/A2FS

# --------------------------------------------------
# Run
# --------------------------------------------------

run: image
	qemu-system-i386 -drive format=raw,file=$(BUILD)/SQUARE.img -m 16M

# --------------------------------------------------
# Clean
# --------------------------------------------------

clean:
	rm -rf $(BUILD)
	$(MAKE) -C formats/A2FS clean
