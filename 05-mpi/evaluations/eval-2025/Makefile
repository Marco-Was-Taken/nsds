MPICC   := mpicc
MPIRUN  := mpirun
CFLAGS  := -Wall -Wextra -O2
LDFLAGS := -lm
BIN_DIR := bin
NP      ?= 4

SRCS := $(wildcard *.c)
BINS := $(patsubst %.c,$(BIN_DIR)/%,$(SRCS))

.PHONY: all run clean

all: $(BINS)

$(BIN_DIR)/%: %.c | $(BIN_DIR)
	$(MPICC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

run: all
	@for b in $(BINS); do \
		echo "=== Running $$b (-np $(NP)) ==="; \
		$(MPIRUN) --oversubscribe -np $(NP) ./$$b; \
	done

clean:
	rm -rf $(BIN_DIR)
