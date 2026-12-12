# Common build rules. The program sets NAME and SRCS (C files) and
# includes this file. menu.s with the CAOS menu word sits with the program.
LIB    := $(dir $(lastword $(MAKEFILE_LIST)))
BUILD  = build
# sdasz80 is not always in the PATH, and sdcpp only finds cc1 there
SDCC_BIN := $(subst \,/,$(word 2,$(shell sdcc --print-search-dirs)))
AS     = $(SDCC_BIN)/sdasz80
export PATH := $(subst /,\,$(SDCC_BIN));$(PATH)
CFLAGS = -mz80 -I$(LIB)include

# Code in ROM banks: for the linker bank n is at n*10000h + 4000h
CODEBANKS ?= 0
BANK_NUMBERS = 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
BANK_DIGITS  = 1 2 3 4 5 6 7 8 9 A B C D E F
BANK_LDFLAGS = $(foreach n,$(wordlist 1,$(CODEBANKS),$(BANK_NUMBERS)),-Wl-b_CODE_$(n)=0x$(word $(n),$(BANK_DIGITS))4000)

# Every file in src/ is a module of the library. From kclib.lib the linker
# only takes the modules the program really needs.
LIB_SRCS = $(filter-out %/crt0_kc.s,$(wildcard $(LIB)src/*.c $(LIB)src/*.s))
LIB_RELS = $(addprefix $(BUILD)/,$(addsuffix .rel,$(basename $(notdir $(LIB_SRCS)))))
KCLIB    = $(BUILD)/kclib.lib
# menu.rel and crt0 have to come first, in this order
OBJS = $(BUILD)/menu.rel $(BUILD)/crt0_kc.rel $(SRCS:%.c=$(BUILD)/%.rel)

all: $(BUILD)/$(NAME).KCC

$(BUILD):
	mkdir $(BUILD)
$(BUILD)/%.rel: %.s | $(BUILD)
	$(AS) -o $@ $<
$(BUILD)/%.rel: $(LIB)src/%.s | $(BUILD)
	$(AS) -o $@ $<
$(BUILD)/%.rel: %.c $(LIB)include/KClib.h | $(BUILD)
	sdcc $(CFLAGS) -c -o $@ $<
$(BUILD)/%.rel: $(LIB)src/%.c $(LIB)include/KClib.h $(wildcard $(LIB)src/*.h) | $(BUILD)
	sdcc $(CFLAGS) -c -o $@ $<
$(KCLIB): $(LIB_RELS)
	rm -f $@
	$(SDCC_BIN)/sdar rc $@ $^
$(BUILD)/$(NAME).ihx: $(OBJS) $(KCLIB)
	sdcc -mz80 --no-std-crt0 --code-loc 0x0200 --data-loc 0 $(BANK_LDFLAGS) -o $@ $(OBJS) $(KCLIB)
$(BUILD)/$(NAME).KCC: $(BUILD)/$(NAME).ihx $(LIB)../tools/ihx2kcc.py
	python $(LIB)../tools/ihx2kcc.py $< $@ --name $(NAME)
