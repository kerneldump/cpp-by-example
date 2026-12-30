# Portable Makefile for TcpServer — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change TcpServer only (see README.md).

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

TARGET := TcpServer
SRC := TcpServer.cpp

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

# The server runs forever, so `make test` drives the built-in --selftest:
# an in-process client connects, sends "hello\n", and asserts the reply
# is "ACK: HELLO\n" (same pattern as HttpServer's self-test).
test: $(TARGET)
	./$(TARGET) --selftest

clean:
	rm -f $(TARGET)
