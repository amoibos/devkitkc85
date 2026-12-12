NAME = SEITEN
SRCS = main.c
include ../../KClib/kclib.mk

$(BUILD)/main.rel: ghost.h
ghost.h: ghost.png $(LIB)../tools/png2kc.py
	python $(LIB)../tools/png2kc.py --sprite --name ghost $< $@
