# Portable Makefile for HttpServer — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change HttpServer only (see README.md).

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

TARGET := HttpServer
SRC := HttpServer.cpp

# Extra link flags: cpp-httplib uses threads internally.
LDLIBS := -pthread

# Third-party dependency: cpp-httplib v0.16.0 (MIT, single header) —
# stdlib has no HTTP server either. Same lib as HttpClient (client and
# server from one header — unlike Go which has both in net/http).
DEP_DIR := deps
DEP_NAME := httplib
DEP_URL := https://github.com/yhirose/cpp-httplib
DEP_TAG := v0.16.0
DEP_INC := -isystem $(DEP_DIR)/$(DEP_NAME)

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME):
	@mkdir -p $(DEP_DIR)
	git clone -q --depth 1 --branch $(DEP_TAG) $(DEP_URL) $@

deps: $(DEP_DIR)/$(DEP_NAME)

$(TARGET): $(SRC) $(DEP_DIR)/$(DEP_NAME)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $< $(LDLIBS)

# Build and execute — this is the "test" for these examples.
# Pass command-line arguments with ARGS, e.g. make run ARGS="foo bar"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# test: the binary's --selftest mode serves + curls itself (in-process;
# no port-cleanup races, no curl dependency). `make run` = the real
# manual server (see the .cpp for the curl instructions).
test: $(TARGET)
	./$(TARGET) --selftest

clean:
	rm -f $(TARGET)

clean-deps:
	rm -rf $(DEP_DIR)
