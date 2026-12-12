NAME = CODE
SRCS = main.c one.c two.c
CODEBANKS = 2
include ../../KClib/kclib.mk

MKBANKS = $(LIB)../tools/mkbanks.py

all: $(BUILD)/$(NAME).rom

$(BUILD)/data.h: data.bin $(MKBANKS) | $(BUILD)
	python $(MKBANKS) header --code $(CODEBANKS) $@ data.bin
$(BUILD)/main.rel $(BUILD)/one.rel $(BUILD)/two.rel: $(BUILD)/data.h test.h
$(BUILD)/$(NAME).rom: $(BUILD)/$(NAME).KCC data.bin $(MKBANKS)
	python $(MKBANKS) image --code $(CODEBANKS) $(BUILD)/$(NAME).ihx $@ $< data.bin
