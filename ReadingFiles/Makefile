# Portable Makefile for ReadingFiles — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change ReadingFiles only (see README.md).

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

TARGET := ReadingFiles
SRC := ReadingFiles.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDLIBS)

# Stage the Go page's sample file (echo hello/go > /tmp/dat) as ./dat
# next to the binary for both `make run` and `make test`, then clean up.
# Run ALWAYS rebuilds ($(MAKE) -B): this folder may be shared between
# a Mac and a Linux box, and a stale foreign-architecture binary fails with
# a confusing shell error, not a clean one. Build what you run.
run:
	@$(MAKE) --no-print-directory -B all
	@printf 'hello\ngo\n' > dat
	./$(TARGET) $(ARGS); rc=$$?; rm -f dat; exit $$rc

# Alias for run, so `make test` works too.
test: run

clean:
	rm -f $(TARGET) dat
	rm -rf $(TARGET).dSYM
