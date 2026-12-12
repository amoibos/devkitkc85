# PICO-Lader. "make" baut das ROM fuer die Hardware, "make mock" das Test-ROM
# mit eingebauten Dateien (MOCKFILES) fuer den Emulator.
BUILD = build
SDCC_BIN := $(subst \,/,$(word 2,$(shell sdcc --print-search-dirs)))
AS = $(SDCC_BIN)/sdasz80
LD = $(SDCC_BIN)/sdldz80
export PATH := $(subst /,\,$(SDCC_BIN));$(PATH)
MOCKFILES ?= $(wildcard ../../examples/01_hello/build/HELLO.KCC)

all: $(BUILD)/lader.rom
mock: $(BUILD)/mock.rom

$(BUILD):
	mkdir $(BUILD)
$(BUILD)/%.rel: %.s | $(BUILD)
	$(AS) -o $@ $<
$(BUILD)/mock.s: mkrom.py $(MOCKFILES) | $(BUILD)
	python mkrom.py mock $@ $(MOCKFILES)
$(BUILD)/mock.rel: $(BUILD)/mock.s
	$(AS) -o $@ $<
$(BUILD)/lader.ihx: $(BUILD)/loader.rel $(BUILD)/port.rel
	$(LD) -n -i -b _CODE=0xC000 $@ $^
$(BUILD)/mock.ihx: $(BUILD)/loader.rel $(BUILD)/mock.rel
	$(LD) -n -i -b _CODE=0xC000 $@ $^
$(BUILD)/%.rom: $(BUILD)/%.ihx mkrom.py
	python mkrom.py bin $< $@

.PHONY: all mock

.DELETE_ON_ERROR:
