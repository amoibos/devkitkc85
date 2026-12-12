NAME = TILES
SRCS = main.c
include ../../KClib/kclib.mk

$(BUILD)/main.rel: tiles.h
tiles.h: tiles.png $(LIB)../tools/png2kc.py
	python $(LIB)../tools/png2kc.py $< $@
