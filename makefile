# =============================================================================
# Generic C Makefile
#
# Layout:
#   include/    headers (.h)
#   src/        all project source (.c), including the file with main()
#   tests/      one .c per test executable (each has its own main)
#   bin/        build output (bin/<TARGET>, bin/tests/*, bin/obj/*.o)
#
# Usage:
#   make          build the project  -> bin/<TARGET>
#   make run      build and run it
#   make test     build and run all tests
#   make release  clean + optimized build
#   make clean    remove bin/
#   make help     list targets
# =============================================================================

# ---- Settings (edit these) --------------------------------------------------
# Name of the final executable (bin/<TARGET>)
TARGET   := app
CC       := gcc
CSTD     := -std=c11
WARNINGS := -Wall -Wextra -Wpedantic #-fanalyzer
OPT      := -O0 -g
# CPPFLAGS: add defines/includes, e.g. -DDEBUG -Ithird_party/foo
CPPFLAGS := -Iinclude
CFLAGS   := $(CSTD) $(WARNINGS) $(OPT)
# LDFLAGS: library paths, e.g. -Llib
LDFLAGS  :=
# LDLIBS: libraries, e.g. -lpthread -lSDL2
LDLIBS   := -lm
# Arguments for: make run ARGS="..."
ARGS     :=

# ---- Directories ------------------------------------------------------------
SRC_DIR  := src
TEST_DIR := tests
BIN_DIR  := bin
OBJ_DIR  := $(BIN_DIR)/obj

# File containing main() (left out of test builds)
MAIN     := $(SRC_DIR)/main.c

# ---- Auto-discovered files (searches subfolders too) ------------------------
SRCS       := $(shell find $(SRC_DIR) -name '*.c' 2>/dev/null)
TEST_SRCS  := $(shell find $(TEST_DIR) -name '*.c' 2>/dev/null)
# Everything except main
LIB_SRCS   := $(filter-out $(MAIN),$(SRCS))

OBJS       := $(SRCS:%.c=$(OBJ_DIR)/%.o)
LIB_OBJS   := $(LIB_SRCS:%.c=$(OBJ_DIR)/%.o)
TEST_OBJS  := $(TEST_SRCS:%.c=$(OBJ_DIR)/%.o)

# tests/test_x.c -> bin/tests/test_x
TESTS      := $(patsubst $(TEST_DIR)/%.c,$(BIN_DIR)/tests/%,$(TEST_SRCS))

# Auto-generated header dependencies (rebuilds when a .h changes)
DEPS       := $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)
DEPFLAGS    = -MMD -MP

# ---- Targets ----------------------------------------------------------------
.PHONY: all run test release clean help
.DEFAULT_GOAL := all
.SECONDARY:   # keep .o files so rebuilds are incremental

all: $(BIN_DIR)/$(TARGET)

# Link the main executable
$(BIN_DIR)/$(TARGET): $(OBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Link a test: its own object + all src objects except main
$(BIN_DIR)/tests/%: $(OBJ_DIR)/$(TEST_DIR)/%.o $(LIB_OBJS)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Compile any .c -> .o (works for src/ and tests/)
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

run: all
	./$(BIN_DIR)/$(TARGET) $(ARGS)

# Build and run every test; stops on first failure
test: $(TESTS)
	@for t in $(TESTS); do \
		echo "==> $$t"; \
		./$$t || { echo "FAILED: $$t"; exit 1; }; \
	done
	@echo "All tests passed."

release: CFLAGS := $(CSTD) $(WARNINGS) -O2 -DNDEBUG
release: clean all

clean:
	rm -rf $(BIN_DIR)

help:
	@echo "Targets:"
	@echo "  all      build $(BIN_DIR)/$(TARGET) (default)"
	@echo "  run      build and run (ARGS=\"...\" to pass arguments)"
	@echo "  test     build and run all tests"
	@echo "  release  optimized build"
	@echo "  clean    remove $(BIN_DIR)/"

-include $(DEPS)