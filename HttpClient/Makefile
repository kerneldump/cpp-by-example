# Portable Makefile for HttpClient — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change HttpClient only (see README.md).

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

TARGET := HttpClient
SRC := HttpClient.cpp

# Extra link flags: cpp-httplib uses threads internally (plain HTTP
# needs no OpenSSL; see the .cpp for the HTTPS story).
LDLIBS := -pthread

# Third-party dependency: cpp-httplib (MIT, single header) — the C++
# stdlib has no HTTP client. `make deps` clones it once; deps/ is
# gitignored. -isystem exempts the vendor header from -Wall -Wextra.
DEP_DIR := deps
DEP_NAME := httplib
DEP_URL := https://github.com/yhirose/cpp-httplib
DEP_TAG := v0.16.0
DEP_INC := -isystem $(DEP_DIR)/$(DEP_NAME)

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

# Alias for run, so `make test` works too.
test: run

clean:
	rm -f $(TARGET)
	rm -rf $(TARGET).dSYM

clean-deps:
	rm -rf $(DEP_DIR)
