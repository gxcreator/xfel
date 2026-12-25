# SPDX-License-Identifier: MIT

ifneq ($(CROSS),)
CC		:= $(CROSS)gcc
OBJCOPY		:= $(CROSS)objcopy
else
CC		:= clang --target=arm-none-eabi
OBJCOPY		:= llvm-objcopy
LDFLAGS		:= -fuse-ld=lld
endif

CFLAGS		:= -Os -Wall -Wextra -ffreestanding -fno-stack-protector -fno-pie
CFLAGS		+= -mcpu=cortex-a53 -marm -mfloat-abi=soft -mno-unaligned-access
LDFLAGS		+= -nostdlib -static -Wl,--build-id=none -Wl,-T,link.ld
INCDIRS		:= -Iinclude -I../include
OBJECTS		:= output/start.o $(patsubst source/%.c,output/%.o,$(wildcard source/*.c))

.PHONY: all clean

all: output/$(NAME).bin

output:
	@mkdir -p $@

output/%.o: source/%.S Makefile ../common.mk | output
	@echo [AS] $<
	@$(CC) $(CFLAGS) $(INCDIRS) -MMD -MP -c $< -o $@

output/%.o: source/%.c Makefile ../common.mk | output
	@echo [CC] $<
	@$(CC) $(CFLAGS) $(INCDIRS) -MMD -MP -c $< -o $@

output/$(NAME).elf: $(OBJECTS) link.ld ../common.ld
	@echo [LD] Linking $@
	@$(CC) $(CFLAGS) $(LDFLAGS) $(OBJECTS) -o $@

output/$(NAME).bin: output/$(NAME).elf
	@echo [OC] Objcopying $@
	@$(OBJCOPY) -O binary $< $@

clean:
	@rm -rf output

-include $(OBJECTS:.o=.d)
