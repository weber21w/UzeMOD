## General Flags
PROJECT = UzeMOD
MCU = atmega644
TARGET = $(PROJECT).elf
CC = avr-gcc
HOSTCC ?= cc
INFO=../gameinfo.properties
# Intermediate source asset; deployed only inside UzeMOD.uze.
BUNDLED_MOD ?= DREAMOFF.MOD
PACK_INFO = UzeMOD-pack.properties
UZEBIN_DIR = ../../../bin
UZENET_CLIENT_DIR ?= ../third_party/uzenet/uzenet-uzebox-client
NETWORK_BAUD ?= 115200

## Kernel settings
KERNEL_DIR = ../../../kernel

KERNEL_OPTIONS = -DVIDEO_MODE=3 -DINTRO_LOGO=0 -DTILE_WIDTH=8 -DSCREEN_TILES_V=15 -DFIRST_RENDER_LINE=68
KERNEL_OPTIONS += -DMAX_SPRITES=1 -DRAM_TILES_COUNT=12 -DRESOLUTION_EXT=1 -DVRAM_TILES_H=32 ##-DSNES_MOUSE=1
KERNEL_OPTIONS += -DUART=2 -DUART_RX_BUFFER_SIZE=128 -DUART_TX_BUFFER_SIZE=8 -DINCLUDE_DEFAULT_WAVES=0
# UzeMOD supplies soundMixerCustom.o, but still uses the VSYNC mix-buffer
# bootstrap in uzeboxCore.c.  NO_CHANNELS removes the unused stock synth/music
# ABI without suppressing initialization of mix_buf, mix_pos, and mix_bank.
KERNEL_OPTIONS += -DSOUND_MIXER=0 -DENABLE_MIXER=0 -DNO_CHANNELS=1 -DCONTROLLERS_VSYNC_READ=0 -DTRANSLUCENT_COLOR=0xC7
KERNEL_OPTIONS += -DPF_USE_LSEEK=1 -DPF_USE_DIR=1 ##-DPF_USE_WRITE=1

# Eight user tiles hold the bars; four remain available for the mouse cursor.
# RX serves network downloads; the adapter transmits directly, so TX stays small.

## Demo settings
##DEMO_OPTIONS = -DFORMAT_EEPROM=1

## Options common to compile, link and assembly rules
COMMON = -mmcu=$(MCU)

## Compile options common for all C compilation units.
CFLAGS = $(COMMON)
CFLAGS += -Wall -gdwarf-2 -std=gnu99 -DF_CPU=28636360UL -O2 -fsigned-char -ffunction-sections 
CFLAGS += -MD -MP -MT $(*F).o -MF dep/$(@F).d 
CFLAGS += $(KERNEL_OPTIONS)
CFLAGS += $(DEMO_OPTIONS) -DUZEMOD_NETWORK_BAUD=$(NETWORK_BAUD)UL
CFLAGS += -mcall-prologues -fdata-sections -ffreestanding -fomit-frame-pointer

## Assembly specific flags
ASMFLAGS = $(COMMON)
ASMFLAGS += $(CFLAGS)
ASMFLAGS += -x assembler-with-cpp -Wa,-gdwarf2

## Linker flags
LDFLAGS = $(COMMON)
LDFLAGS += -Wl,-Map=$(PROJECT).map 
LDFLAGS += -Wl,-gc-sections 


## Intel Hex file production flags
HEX_FLASH_FLAGS = -R .eeprom

HEX_EEPROM_FLAGS = -j .eeprom
HEX_EEPROM_FLAGS += --set-section-flags=.eeprom="alloc,load"
HEX_EEPROM_FLAGS += --change-section-lma .eeprom=0 --no-change-warnings


## Objects that must be built in order to link
OBJECTS = uzeboxVideoEngineCore.o uzeboxCore.o uzeboxVideoEngine.o spiram.o pff.o diskio.o $(PROJECT).o soundMixerCustom.o unfs_client.o uzenet_boot_client.o UzenetPlatform.o

## Objects explicitly added by the user
LINKONLYOBJECTS = 

## Include Directories
INCLUDES = -I"$(KERNEL_DIR)" -I"$(UZENET_CLIENT_DIR)"

## Resources
RESOURCES = ../data/tiles.inc #../data/adpcm.inc

## Build
all: $(RESOURCES) $(TARGET) $(PROJECT).hex $(PROJECT).eep $(PROJECT).lss $(PROJECT).uze size check-ram

## Rebuild graphics resources
../data/tiles.inc: ../data/tiles.png ../data/tiles.xml
	$(UZEBIN_DIR)/gconvert ../data/tiles.xml

#../data/adpcm.inc: ../data/UzeMOD.raw
#	$(UZEBIN_DIR)/dconvert ../data/adpcm.cfg

## Compile Kernel files
uzeboxVideoEngineCore.o: $(KERNEL_DIR)/uzeboxVideoEngineCore.s
	$(CC) $(INCLUDES) $(ASMFLAGS) -c  $<

uzeboxCore.o: $(KERNEL_DIR)/uzeboxCore.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

soundMixerCustom.o: ../soundMixerCustom.s
	$(CC) $(INCLUDES) $(ASMFLAGS) -c  $<

uzeboxVideoEngine.o: $(KERNEL_DIR)/uzeboxVideoEngine.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

diskio.o: $(KERNEL_DIR)/petitfatfs/diskio.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

pff.o: $(KERNEL_DIR)/petitfatfs/pff.c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

spiram.o: $(KERNEL_DIR)/spiram.s $(DIRS)
	$(CC) $(INCLUDES) $(ASMFLAGS) -c $< -o $@

unfs_client.o: $(UZENET_CLIENT_DIR)/unfs_client.c
	$(CC) $(INCLUDES) $(CFLAGS) -Os -c $< -o $@
uzenet_boot_client.o: $(UZENET_CLIENT_DIR)/uzenet_boot_client.c
	$(CC) $(INCLUDES) $(CFLAGS) -Os -c $< -o $@
UzenetPlatform.o: ../UzenetPlatform.c
	$(CC) $(INCLUDES) $(CFLAGS) -Os -c $< -o $@

## Compile sources
$(PROJECT).o: ../$(PROJECT).c
	$(CC) $(INCLUDES) $(CFLAGS) -c  $<

.PHONY: FORCE_NETWORK_CONFIG
FORCE_NETWORK_CONFIG:

.network-build-config: FORCE_NETWORK_CONFIG
	@printf '%s\n' '$(CFLAGS) $(UZENET_CLIENT_DIR)' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(OBJECTS): Makefile .network-build-config

##Link
$(TARGET): $(OBJECTS)
	 $(CC) $(LDFLAGS) $(OBJECTS) $(LINKONLYOBJECTS) $(LIBDIRS) $(LIBS) -o $(TARGET)

%.hex: $(TARGET)
	avr-objcopy -O ihex $(HEX_FLASH_FLAGS)  $< $@

%.eep: $(TARGET)
	-avr-objcopy $(HEX_EEPROM_FLAGS) -O ihex $< $@ || exit 0

%.lss: $(TARGET)
	avr-objdump -h -S $< > $@

# Regenerate properties when the selected dependency changes, even if the
# replacement source file is older than the current UZE.
$(PACK_INFO): $(INFO) FORCE
	cat $(INFO) > $@.tmp
	printf 'dependency=%s\n' '$(BUNDLED_MOD)' >> $@.tmp
	cmp -s $@.tmp $@ || mv $@.tmp $@
	rm -f $@.tmp

%.uze: $(PROJECT).hex $(PACK_INFO) $(BUNDLED_MOD)
	$(UZEBIN_DIR)/packrom $(PROJECT).hex $@ $(PACK_INFO)

.PHONY: FORCE test check-package check-ram
FORCE:

test:
	$(HOSTCC) -std=c99 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined ../tests/player_ui_test.c -o player_ui_test
	./player_ui_test

check-package: $(PROJECT).uze
	python3 ../tests/check_uze.py $(PROJECT).uze '$(BUNDLED_MOD)'

check-ram: $(TARGET)
	@used=$$(avr-size -A $(TARGET) | awk '$$1==".data" || $$1==".bss" || $$1==".noinit" {n+=$$2} END {print n}'); \
	if [ "$$used" -gt 3584 ]; then echo "ERROR: less than 512 bytes remain for AVR stack/interrupts"; exit 1; fi

size: ${TARGET}
	@echo
	@avr-size -C --mcu=${MCU} ${TARGET}

## Clean target
.PHONY: clean
clean:
	-rm -rf $(RESOURCES) $(OBJECTS) $(PROJECT).* dep/* *.uze $(PACK_INFO) $(PACK_INFO).tmp player_ui_test .network-build-config .network-build-config.tmp


## Other dependencies
-include $(shell mkdir dep 2>/dev/null) $(wildcard dep/*)

