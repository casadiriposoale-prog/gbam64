# SPDX-License-Identifier: CC0-1.0
BLOCKSDS ?= /opt/blocksds/core

NAME := gba_wireless_link_02
GAME_TITLE := GBA Wireless Link
GAME_SUBTITLE := MAC Finder 0.2

ifeq ($(DEBUG),1)
    ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi_debug.elf
    LIBS := -ldswifi9d_noip -lnds9d
else
    ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi.elf
    LIBS := -ldswifi9_noip -lnds9
endif

LIBDIRS := $(BLOCKSDS)/libs/dswifi \
           $(BLOCKSDS)/libs/libnds

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
