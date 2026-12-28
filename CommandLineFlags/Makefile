# Portable Makefile for CommandLineFlags — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.
# Copy this template for new topics; change CommandLineFlags only (see cpp/README.md).

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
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
	git clone -q --depth 1 --branch $(DEP_TAG) $(DEP_URL) $@

deps: $(DEP_DIR)/$(DEP_NAME)

$(TARGET): $(SRC) $(DEP_DIR)/$(DEP_NAME)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# Alias for run, so `make test` works too. For this CLI topic the test
# runs the go-by-example demo invocation.
test: $(TARGET)
	./$(TARGET) --word hello --bool --numb 13 765 emails

clean:
	rm -f $(TARGET)

clean-deps:
	rm -rf $(DEP_DIR)
