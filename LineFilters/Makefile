# Portable Makefile for LineFilters — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.
# Copy this template for new topics; change LineFilters only (see cpp/README.md).

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
endif

TARGET := LineFilters
SRC := LineFilters.cpp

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

# test: pipe sample lines through the filter (stdin is the point of
# this example — `make test` exercises the real path). `make run`
# reads YOUR stdin, like the Go page's terminal session.
test: $(TARGET)
	printf 'hello\nGo programmers\n' | ./$(TARGET)

clean:
	rm -f $(TARGET)
