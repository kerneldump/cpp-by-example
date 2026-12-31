# Portable Makefile for ChannelSynchronization — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change ChannelSynchronization only (see README.md).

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

TARGET := ChannelSynchronization
SRC := ChannelSynchronization.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS := -pthread   # std::thread needs POSIX threads

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDLIBS)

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
