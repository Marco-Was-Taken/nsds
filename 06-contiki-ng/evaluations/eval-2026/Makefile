# Rileva automaticamente tutti i .c nella cartella (escluso symbols.c)
CONTIKI_PROJECT = $(basename $(filter-out symbols.c,$(wildcard *.c)))
all: $(CONTIKI_PROJECT)

CONTIKI ?= ../nsds-contiki-ng
include $(CONTIKI)/Makefile.include
