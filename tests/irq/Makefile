LIB    = ../../KClib
BUILD  = build
SDCC_BIN := $(subst \,/,$(word 2,$(shell sdcc --print-search-dirs)))
AS     = $(SDCC_BIN)/sdasz80
export PATH := $(subst /,\,$(SDCC_BIN));$(PATH)
CFLAGS = -mz80 -I$(LIB)/include
COMMON = $(BUILD)/menu.rel $(BUILD)/crt0_kc.rel $(BUILD)/main.rel          $(BUILD)/print.rel $(BUILD)/caos.rel
LINK   = sdcc -mz80 --no-std-crt0 --code-loc 0x0200 --data-loc 0

# IRQT with the wrapper, NOIRQ as cross-check without it
all: $(BUILD)/IRQT.KCC $(BUILD)/NOIRQ.KCC

$(BUILD):
	mkdir $(BUILD)
$(BUILD)/%.rel: %.s | $(BUILD)
	$(AS) -o $@ $<
$(BUILD)/%.rel: $(LIB)/src/%.s | $(BUILD)
	$(AS) -o $@ $<
$(BUILD)/main.rel: main.c $(LIB)/include/KClib.h | $(BUILD)
	sdcc $(CFLAGS) -c -o $@ $<
$(BUILD)/print.rel: $(LIB)/src/print.c $(LIB)/include/KClib.h | $(BUILD)
	sdcc $(CFLAGS) -c -o $@ $<
$(BUILD)/IRQT.ihx: $(COMMON) $(BUILD)/irq.rel
	$(LINK) -o $@ $^
$(BUILD)/NOIRQ.ihx: $(COMMON) $(BUILD)/noirq.rel
	$(LINK) -o $@ $^
$(BUILD)/%.KCC: $(BUILD)/%.ihx
	python ../../tools/ihx2kcc.py $< $@ --name $*
