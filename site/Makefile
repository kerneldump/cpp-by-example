# Makefile for the local C++ by Example web viewer (site/).
# Usage:
#   make start                  # build & start background server on 127.0.0.1:8080
#   make stop                   # stop background server
#   make restart                # restart background server
#   make status                 # check whether server is running
#   make open                   # open server URL in default browser
#   make run                    # build & run server in foreground
#   make start ADDR=:9000       # start on a custom address/port
#   make start FLAGS=-regen     # re-run all 85 examples, then serve

GO        ?= go
TARGET    := site
SRCS      := main.go go.mod go.sum style.css templates/index.html templates/topic.html

ADDR      ?= 127.0.0.1:8080
SRC_DIR   ?= ..
FLAGS     ?=

PID_FILE  := .site.pid
LOG_FILE  := .site.log
CACHE_DIR := $(SRC_DIR)/.site-cache

UNAME_S   := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    OPEN_CMD := open
else
    OPEN_CMD := xdg-open
endif

# Normalize ":8080" or "0.0.0.0:8080" into a browsable "http://127.0.0.1:8080/" URL.
define RESOLVE_URL
url_addr="$(ADDR)"; \
case "$$url_addr" in \
    :*)        url_addr="127.0.0.1$$url_addr" ;; \
    0.0.0.0:*) url_addr="127.0.0.1:$${url_addr#0.0.0.0:}" ;; \
esac; \
url="http://$$url_addr/"
endef

# True (exit 0) when PID_FILE points to a live `site` process.
define IS_RUNNING
[ -f "$(PID_FILE)" ] && \
pid=$$(cat "$(PID_FILE)" 2>/dev/null) && \
[ -n "$$pid" ] && \
kill -0 "$$pid" 2>/dev/null && \
{ comm=$$(ps -p "$$pid" -o comm= 2>/dev/null || true); \
  [ -z "$$comm" ] || printf '%s\n' "$$comm" | grep -q "$(TARGET)"; }
endef

.PHONY: all build start stop restart status open logs run test clean clean-cache

all: build

# build/start/run ALWAYS rebuild ($(MAKE) -B): this folder may be shared
# between a Mac and a Linux box, and a stale foreign-architecture site
# binary fails with a confusing shell error, not a clean one.
build:
	@$(MAKE) --no-print-directory -B $(TARGET)

$(TARGET): $(SRCS)
	$(GO) build -o $(TARGET) .

start:
	@$(RESOLVE_URL); \
	if $(IS_RUNNING); then \
		echo "site already running (pid $$pid) -> $$url"; \
		exit 0; \
	fi; \
	$(MAKE) --no-print-directory -B $(TARGET) || exit $$?; \
	rm -f "$(PID_FILE)"; \
	nohup ./$(TARGET) -src "$(SRC_DIR)" -addr "$(ADDR)" $(FLAGS) </dev/null >"$(LOG_FILE)" 2>&1 & \
	pid=$$!; \
	echo "$$pid" >"$(PID_FILE)"; \
	ready=0; \
	i=0; \
	while [ $$i -lt 10 ]; do \
		if ! kill -0 "$$pid" 2>/dev/null; then \
			rm -f "$(PID_FILE)"; \
			echo "site failed to start (see $(LOG_FILE)):" >&2; \
			cat "$(LOG_FILE)" >&2; \
			exit 1; \
		fi; \
		if grep -q "cpp-by-example site:" "$(LOG_FILE)" 2>/dev/null; then \
			sleep 0.1; \
			if ! kill -0 "$$pid" 2>/dev/null; then \
				rm -f "$(PID_FILE)"; \
				echo "site failed to bind $(ADDR) (see $(LOG_FILE)):" >&2; \
				cat "$(LOG_FILE)" >&2; \
				exit 1; \
			fi; \
			ready=1; \
			break; \
		fi; \
		sleep 0.1; \
		i=$$((i + 1)); \
	done; \
	if [ $$ready -eq 1 ]; then \
		echo "site started (pid $$pid) -> $$url"; \
	else \
		echo "site starting (pid $$pid, warming topic cache in background; log: $(LOG_FILE)) -> $$url"; \
	fi

stop:
	@if ! [ -f "$(PID_FILE)" ]; then \
		echo "site is not running"; \
		exit 0; \
	fi; \
	if ! ( $(IS_RUNNING) ); then \
		rm -f "$(PID_FILE)"; \
		echo "site is not running (removed stale $(PID_FILE))"; \
		exit 0; \
	fi; \
	pid=$$(cat "$(PID_FILE)"); \
	kill "$$pid" 2>/dev/null || true; \
	i=0; \
	while [ $$i -lt 30 ] && kill -0 "$$pid" 2>/dev/null; do \
		sleep 0.1; \
		i=$$((i + 1)); \
	done; \
	if kill -0 "$$pid" 2>/dev/null; then \
		kill -9 "$$pid" 2>/dev/null || true; \
	fi; \
	rm -f "$(PID_FILE)"; \
	echo "site stopped (pid $$pid)"

restart:
	@$(MAKE) --no-print-directory stop
	@$(MAKE) --no-print-directory start

status:
	@$(RESOLVE_URL); \
	if $(IS_RUNNING); then \
		echo "site is running (pid $$pid) -> $$url"; \
	elif [ -f "$(PID_FILE)" ]; then \
		echo "site is stopped (stale $(PID_FILE) present)"; \
		exit 1; \
	else \
		echo "site is stopped"; \
		exit 1; \
	fi

open:
	@$(RESOLVE_URL); \
	echo "opening $$url"; \
	$(OPEN_CMD) "$$url"

logs:
	@if [ -f "$(LOG_FILE)" ]; then \
		tail -n 50 "$(LOG_FILE)"; \
	else \
		echo "no log file ($(LOG_FILE))"; \
	fi

run:
	@if $(IS_RUNNING); then \
		echo "site is already running in background (pid $$pid); run 'make stop' first" >&2; \
		exit 1; \
	fi
	@$(MAKE) --no-print-directory -B $(TARGET)
	./$(TARGET) -src "$(SRC_DIR)" -addr "$(ADDR)" $(FLAGS)

test:
	$(GO) vet ./...
	$(GO) test -race ./...

clean: stop
	rm -f $(TARGET) $(LOG_FILE)

clean-cache:
	rm -rf "$(CACHE_DIR)"
