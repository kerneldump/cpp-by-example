# Portable Makefile for Xml — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.
# Copy this template for new topics; change Xml only (see README.md).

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

TARGET := Xml
SRC := Xml.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party: pugixml (MIT/zlib — stdlib has NO XML; Go's encoding/xml
# does marshal/unmarshal via STRUCT TAGS, which needs reflection C++
# doesn't have: the port's mappings are written by hand, and that IS
# the topic). Shallow clone + pugixml.cpp compiled separately with -w
# (vendor code doesn't obey our -Werror, same policy as Sha256's .c).
DEP_DIR := deps
DEP_NAME := pugixml
DEP_VER := v1.14
DEP_SRC := $(DEP_DIR)/$(DEP_NAME)/src
DEP_INC := -isystem $(DEP_SRC)
DEP_OBJ := pugixml_dep.o

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_DIR)/$(DEP_NAME):
	@test -d '$@' || git clone --depth 1 --branch $(DEP_VER) https://github.com/zeux/pugixml $@

deps: $(DEP_DIR)/$(DEP_NAME)

# pugixml.cpp only EXISTS after the clone. Don't list it as a
# prerequisite with an order-only `|` clone target: make then demands a
# rule for a file it has never heard of ("No rule to make target
# deps/pugixml/src/pugixml.cpp") on a fresh checkout — directory rules
# only guarantee existence, not which files they create. Depend on the
# CLONE target itself and compile the path it is known to produce.
$(DEP_OBJ): $(DEP_DIR)/$(DEP_NAME)
	$(CXX) $(CXX_STD) -w -O2 -c -o $@ $(DEP_SRC)/pugixml.cpp

$(TARGET): $(SRC) $(DEP_OBJ)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $(SRC) $(DEP_OBJ) $(LDLIBS)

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
	rm -f $(TARGET) $(DEP_OBJ)
	rm -rf $(TARGET).dSYM

clean-deps:
	rm -rf $(DEP_DIR)
