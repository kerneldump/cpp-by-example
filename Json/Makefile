# Portable Makefile for Json — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change Json only (see README.md).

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

TARGET := Json
SRC := Json.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party dependency: nlohmann/json v3.11.3 (MIT, single header) —
# the C++ stdlib has no JSON. Unlike cppcodec/cxxopts we fetch the ONE
# release header (920KB) with curl instead of cloning the whole repo
# (the repo is ~70MB of tests/docs for one file). deps/ is gitignored.
DEP_DIR := deps
DEP_FILE := $(DEP_DIR)/nlohmann/json.hpp
DEP_URL := https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
DEP_INC := -isystem $(DEP_DIR)

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_FILE):
	@mkdir -p $(DEP_DIR)/nlohmann
	@test -f '$@' || curl -sL --fail -o $@ $(DEP_URL)

deps: $(DEP_FILE)

$(TARGET): $(SRC) $(DEP_FILE)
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
