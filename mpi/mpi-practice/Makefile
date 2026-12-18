MPICC   := mpicc
CFLAGS  := -Wall -Wextra -O2
LDFLAGS := -lm
BIN_DIR := bin

SRCS    := $(wildcard *.c)
BINS    := $(patsubst %.c,$(BIN_DIR)/%,$(SRCS))
SUBDIRS := $(patsubst %/Makefile,%,$(wildcard */Makefile))

.PHONY: all clean $(SUBDIRS)

all: $(BINS) $(SUBDIRS)

$(BIN_DIR)/%: %.c | $(BIN_DIR)
	$(MPICC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(SUBDIRS):
	$(MAKE) -C $@

clean:
	rm -rf $(BIN_DIR)
	@for d in $(SUBDIRS); do $(MAKE) -C $$d clean; done
