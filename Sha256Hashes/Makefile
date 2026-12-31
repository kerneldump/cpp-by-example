# Portable Makefile for Sha256Hashes — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifneq ($(filter default undefined,$(origin CXX)),)
    ifeq ($(UNAME_S),Darwin)
        CXX := clang++
    else
        CXX := g++
    endif
endif

TARGET := Sha256Hashes
SRC := Sha256Hashes.cpp

ifneq ($(filter default undefined,$(origin CC)),)
    ifeq ($(UNAME_S),Darwin)
        CC := clang
    else
        CC := gcc
    endif
endif

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party dep: Brad Conte's public-domain SHA-256 (two files,
# curl-fetched — same single-file policy as Json's nlohmann header).
DEP_DIR := deps
DEP_NAME := crypto-algorithms
DEP_REV := cfbde48414baacf51fc7c74f275190881f037d32
DEP_BASE := https://raw.githubusercontent.com/B-Con/crypto-algorithms/$(DEP_REV)
DEP_INC := -isystem $(DEP_DIR)/$(DEP_NAME)
DEP_OBJ := sha256_dep.o

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h:
	@mkdir -p $(DEP_DIR)/$(DEP_NAME)
	@test -f '$@' || curl -sL --fail -o $@ $(DEP_BASE)/$(notdir $@)

deps: $(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h

# Compile the vendored C file as C11 WITHOUT our -Wall -Wextra -Werror (-w):
# it isn't our code; -isystem exempts its header the same way.
$(DEP_OBJ): $(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h
	$(CC) -std=c11 -O2 -w -c $< -o $@

$(TARGET): $(SRC) $(DEP_OBJ)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $(SRC) $(DEP_OBJ) $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Run ALWAYS rebuilds ($(MAKE) -B): this folder may be shared between
# a Mac and a Linux box, and a stale foreign-architecture binary fails with
# a confusing shell error, not a clean one. Build what you run.
run:
	@$(MAKE) --no-print-directory -B all
	./$(TARGET) $(ARGS)

# Alias for run, so `make test` works too.
test: run

clean:
	rm -f $(TARGET) $(DEP_OBJ)
	rm -rf $(TARGET).dSYM

clean-deps:
	rm -rf $(DEP_DIR)
