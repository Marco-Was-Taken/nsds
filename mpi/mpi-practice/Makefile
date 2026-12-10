MPICC   := mpicc
CFLAGS  := -Wall -Wextra -O2
LDFLAGS := -lm
BIN_DIR := bin

SRCS := $(wildcard *.c)
BINS := $(patsubst %.c,$(BIN_DIR)/%,$(SRCS))

.PHONY: all clean

all: $(BINS)

$(BIN_DIR)/%: %.c | $(BIN_DIR)
	$(MPICC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BIN_DIR)
