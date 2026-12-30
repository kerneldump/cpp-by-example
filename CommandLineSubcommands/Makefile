# Portable Makefile for CommandLineSubcommands — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change CommandLineSubcommands only (see README.md).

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

TARGET := CommandLineSubcommands
SRC := CommandLineSubcommands.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# For this CLI topic, `make test` runs the go-by-example demo invocations
# (bare `make run` prints usage and exits 1 — like the Go original).
test: $(TARGET)
	./$(TARGET) ping -n 3
	./$(TARGET) pong
	./$(TARGET) pong -c custom

clean:
	rm -f $(TARGET)
