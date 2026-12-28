# Portable Makefile for Sha256Hashes — works on macOS (clang++) and
# Linux/Docker (g++). Each topic directory in cpp/ has its own Makefile.

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

# Pick a compiler per platform: clang++ is native on macOS, g++ on Linux.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    CXX ?= clang++
else
    CXX ?= g++
endif

TARGET := Sha256Hashes
SRC := Sha256Hashes.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party dep: Brad Conte's public-domain SHA-256 (two files,
# curl-fetched — same single-file policy as Json's nlohmann header).
DEP_DIR := deps
DEP_NAME := crypto-algorithms
DEP_BASE := https://raw.githubusercontent.com/B-Con/crypto-algorithms/master
DEP_INC := -isystem $(DEP_DIR)/$(DEP_NAME)
DEP_OBJ := sha256_dep.o

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h:
	@mkdir -p $(DEP_DIR)/$(DEP_NAME)
	curl -sL --fail -o $@ $(DEP_BASE)/$(notdir $@)

deps: $(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h

# Compile the vendored C file WITHOUT our -Wall -Wextra -Werror (-w):
# it isn't our code; -isystem exempts its header the same way.
$(DEP_OBJ): $(DEP_DIR)/$(DEP_NAME)/sha256.c $(DEP_DIR)/$(DEP_NAME)/sha256.h
	$(CXX) $(CXX_STD) -O2 -w -c $< -o $@

$(TARGET): $(SRC) $(DEP_OBJ)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $(SRC) $(DEP_OBJ) $(LDLIBS)

# Build and execute — this is the "test" for these examples.
run: $(TARGET)
	./$(TARGET) $(ARGS)

# Alias for run, so `make test` works too.
test: run

clean:
	rm -f $(TARGET) $(DEP_OBJ)

clean-deps:
	rm -rf $(DEP_DIR)
