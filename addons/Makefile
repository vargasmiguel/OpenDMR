# The installable add-ons (docs/addons.md):
#
#   make                -> build/dm32/tetris.mod ..., installed with tools/addons/addon_tool.py
#   make TARGET=dm32    another radio: its targets/<name>.mk and .ld
#
# An add-on is a folder with its .c files and an addon.mk: NAME (the menu's), VERSION. The toolchain as src/Makefile's.

TARGET ?= dm32
include targets/$(TARGET).mk

CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
READELF := $(CROSS)readelf
PYTHON  ?= $(shell python3 -c "print('python3')" 2>/dev/null || echo python)

BUILD  := build/$(TARGET)
ADDONS := $(patsubst %/addon.mk,%,$(wildcard */addon.mk))
CFLAGS := $(TARGET_CFLAGS) -Isdk -Os -std=gnu11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -MMD -MP

all: $(ADDONS:%=$(BUILD)/%.mod)

define ADDON
include $(1)/addon.mk
$(1)_ARGS := --name "$$(NAME)" --version "$$(VERSION)"
$(1)_OBJS := $$(patsubst %.c,$(BUILD)/%.o,$$(wildcard $(1)/*.c))
$(BUILD)/$(1).elf: $$($(1)_OBJS) addon.ld targets/$(TARGET).ld
	$(CC) $(TARGET_CFLAGS) -nostartfiles -Wl,--gc-sections,--fatal-warnings,--no-warn-rwx-segments -L. \
	  -T targets/$(TARGET).ld -Wl,-Map,$$(@:.elf=.map) -o $$@ $$($(1)_OBJS) -lc -lgcc
$(BUILD)/$(1).mod: $(BUILD)/$(1).elf $(1)/addon.mk ../tools/addons/mkaddon.py
	@$(READELF) -A $$< | grep -q '"$(TARGET_CPU)"' || { echo "  ERROR: $$< is not $(TARGET_CPU) code"; exit 1; }
	$(OBJCOPY) -O binary $$< $$(@:.mod=.bin)
	$(PYTHON) ../tools/addons/mkaddon.py $$< $$(@:.mod=.bin) $$@ --id $(1) --target $(TARGET_ID) $$($(1)_ARGS)
endef
$(foreach a,$(ADDONS),$(eval $(call ADDON,$(a))))

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf build

-include $(wildcard $(BUILD)/*/*.d)
.PHONY: all clean
.SECONDARY:
