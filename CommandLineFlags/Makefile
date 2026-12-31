# Portable Makefile for CommandLineFlags — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change CommandLineFlags only (see README.md).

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

TARGET := CommandLineFlags
SRC := CommandLineFlags.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party dependency: cxxopts (MIT, header-only) — the C++ stdlib
# has no flags parser (Go's flag package). `make deps` clones it once;
# deps/ is gitignored. -isystem (not -I) so the library's headers are
# exempt from our -Wall -Wextra -Werror.
DEP_DIR := deps
DEP_NAME := cxxopts
DEP_URL := https://github.com/jarro2783/cxxopts
DEP_TAG := v3.2.1
DEP_INC := -isystem $(DEP_DIR)/$(DEP_NAME)/include

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME):
	@mkdir -p $(DEP_DIR)
	@test -d '$@' || git clone -q --depth 1 --branch $(DEP_TAG) $(DEP_URL) $@

deps: $(DEP_DIR)/$(DEP_NAME)

$(TARGET): $(SRC) $(DEP_DIR)/$(DEP_NAME)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
# Run ALWAYS rebuilds ($(MAKE) -B): this folder may be shared between
# a Mac and a Linux box, and a stale foreign-architecture binary fails with
# a confusing shell error, not a clean one. Build what you run.
run:
	@$(MAKE) --no-print-directory -B all
	./$(TARGET) $(ARGS)

# For this CLI topic, `make test` runs the go-by-example demo invocation
# (bare `make run` prints the default values).
test:
	@$(MAKE) --no-print-directory -B all
	./$(TARGET) --word hello --bool --numb 13 765 emails

clean:
	rm -f $(TARGET)
	rm -rf $(TARGET).dSYM

clean-deps:
	rm -rf $(DEP_DIR)
