PROJECT = temp_sensor
OPENCM3_DIR = ./libopencm3
LDSCRIPT = stm32f103c8t6.ld

CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

ARCH_FLAGS = -mcpu=cortex-m3 -mthumb -msoft-float
CFLAGS = -O2 -g -Wall -Wextra -std=c11 $(ARCH_FLAGS) \
         -DSTM32F1 -I$(OPENCM3_DIR)/include
LDFLAGS = --static -nostartfiles -T$(LDSCRIPT) $(ARCH_FLAGS) \
          -L$(OPENCM3_DIR)/lib -Wl,--gc-sections
LDLIBS = -lopencm3_stm32f1 -Wl,--start-group -lc -lgcc -lnosys -Wl,--end-group

all: $(PROJECT).bin

$(PROJECT).elf: main.c $(LDSCRIPT)
	$(CC) $(CFLAGS) $(LDFLAGS) main.c $(LDLIBS) -o $@
	$(SIZE) $@

$(PROJECT).bin: $(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

flash: $(PROJECT).bin
	st-flash --reset write $(PROJECT).bin 0x8000000

clean:
	rm -f $(PROJECT).elf $(PROJECT).bin

.PHONY: all flash clean