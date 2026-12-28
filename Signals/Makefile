# Portable Makefile for Signals — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.
# Copy this template for new topics; change Signals only (see cpp/README.md).

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
endif

TARGET := Signals
SRC := Signals.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS := -pthread

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# `make test` simulates the user's Ctrl-C (raise(SIGINT) after 100ms);
# `make run` waits for a REAL signal, like the Go page instructs.
test: $(TARGET)
	./$(TARGET) --selftest

clean:
	rm -f $(TARGET)
