# Portable Makefile for NonBlockingChannelOperations — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change NonBlockingChannelOperations only (see README.md).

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

TARGET := NonBlockingChannelOperations
SRC := NonBlockingChannelOperations.cpp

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

# make test = the printed demo PLUS the threaded rendezvous self-check
# (blocking send/receive — what single-threaded main() never exercised;
# the deadlock the old Channel had was invisible to the demo output).
test: $(TARGET)
	./$(TARGET)
	./$(TARGET) --rendezvous-check

clean:
	rm -f $(TARGET)
