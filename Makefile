CC      = tricore-elf-gcc
OBJCOPY = tricore-elf-objcopy
SIZE    = tricore-elf-size

CFLAGS  = -mcpu=tc23xx -O2 -Wall -Wextra -ffreestanding -nostdlib -fdata-sections -ffunction-sections
LDFLAGS = -T linker/tc234_ram.ld -nostartfiles -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/tc234_bsl.map

BUILD_DIR = build
TARGET    = $(BUILD_DIR)/tc234_bsl

all: $(TARGET).elf $(TARGET).bin $(TARGET).hex

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET).elf: src/main_bsl.c linker/tc234_ram.ld | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) src/main_bsl.c -o $@
	$(SIZE) $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
