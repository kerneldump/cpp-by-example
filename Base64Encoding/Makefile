# Portable Makefile for Base64Encoding — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.
# Copy this template for new topics; change Base64Encoding only (see cpp/README.md).

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
endif

TARGET := Base64Encoding
SRC := Base64Encoding.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party dependency: cppcodec (MIT, header-only) — the C++ stdlib
# has no base64. `make deps` clones it once; deps/ is gitignored.
DEP_DIR := deps
DEP_NAME := cppcodec
DEP_URL := https://github.com/tplgy/cppcodec
DEP_INC := -I$(DEP_DIR)/$(DEP_NAME)

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME):
	@mkdir -p $(DEP_DIR)
	git clone -q --depth 1 $(DEP_URL) $@

deps: $(DEP_DIR)/$(DEP_NAME)

$(TARGET): $(SRC) $(DEP_DIR)/$(DEP_NAME)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# Alias for run, so `make test` works too.
test: run

clean:
	rm -f $(TARGET)

clean-deps:
	rm -rf $(DEP_DIR)
