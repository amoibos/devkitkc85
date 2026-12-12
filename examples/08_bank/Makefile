# 512-KByte-ROM fuer das M049: build/BANK.rom
NAME = BANK
SRCS = main.c
include ../../KClib/kclib.mk

MKBANKS = $(LIB)../tools/mkbanks.py
DATA = $(BUILD)/levels.bin

all: $(BUILD)/$(NAME).rom

$(DATA): gen.py | $(BUILD)
	python gen.py $@
$(BUILD)/data.h: $(DATA) $(MKBANKS)
	python $(MKBANKS) header $@ $(DATA)
$(BUILD)/main.rel: $(BUILD)/data.h
$(BUILD)/$(NAME).rom: $(BUILD)/$(NAME).KCC $(DATA) $(MKBANKS)
	python $(MKBANKS) image $@ $< $(DATA)
