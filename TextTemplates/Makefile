# Portable Makefile for TextTemplates — works on macOS (clang++) and
# Linux (g++). Each topic directory has its own standalone Makefile.

CXX_STD := -std=c++17
CXXFLAGS := $(CXX_STD) -Wall -Wextra -Werror

UNAME_S := $(shell uname -s)
ifneq ($(filter default undefined,$(origin CXX)),)
    ifeq ($(UNAME_S),Darwin)
        CXX := clang++
    else
        CXX := g++
    endif
endif

TARGET := TextTemplates
SRC := TextTemplates.cpp

# Extra link flags (e.g. -pthread for std::thread topics).
LDLIBS :=

# Third-party: inja (jinja-like templates — stdlib has NOTHING close to
# Go's text/template) + its dependency nlohmann/json. Both are single
# release headers fetched with curl into deps/ (gitignored). inja's
# single_include is vendored-ready; nlohmann uses the release asset.
DEP_DIR := deps
DEP_JSON := $(DEP_DIR)/nlohmann/json.hpp
DEP_INJA := $(DEP_DIR)/inja/inja.hpp
JSON_URL := https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
INJA_URL := https://raw.githubusercontent.com/pantor/inja/v3.4.0/single_include/inja/inja.hpp
DEP_INC := -isystem $(DEP_DIR)

.PHONY: all run test clean deps clean-deps

all: $(TARGET)

$(DEP_JSON):
	@mkdir -p $(DEP_DIR)/nlohmann
	@test -f '$@' || curl -sL --fail -o $@ $(JSON_URL)

$(DEP_INJA): $(DEP_JSON)
	@mkdir -p $(DEP_DIR)/inja
	@test -f '$@' || curl -sL --fail -o $@ $(INJA_URL)

deps: $(DEP_INJA)

$(TARGET): $(SRC) $(DEP_INJA)
	$(CXX) $(CXXFLAGS) $(DEP_INC) -o $@ $< $(LDLIBS)

# Run ALWAYS rebuilds ($(MAKE) -B): this folder may be shared between
# a Mac and a Linux box, and a stale foreign-architecture binary fails with
# a confusing shell error, not a clean one. Build what you run.
run:
	@$(MAKE) --no-print-directory -B all
	./$(TARGET) $(ARGS)

test: run

clean:
	rm -f $(TARGET)
	rm -rf $(TARGET).dSYM

clean-deps:
	rm -rf $(DEP_DIR)
