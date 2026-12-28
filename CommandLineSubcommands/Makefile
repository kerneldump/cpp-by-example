# Portable Makefile for CommandLineSubcommands — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.
# Copy this template for new topics; change CommandLineSubcommands only (see cpp/README.md).

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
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

# Alias for run, so `make test` works too. For this CLI topic the test
# runs the go-by-example demo invocations (a bare run just prints usage
# and exits 1 — like the Go original).
test: $(TARGET)
	./$(TARGET) ping -n 3
	./$(TARGET) pong
	./$(TARGET) pong -c custom

clean:
	rm -f $(TARGET)
