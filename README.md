# C++ by Example

A complete C++ port of all 85 examples from [Go by Example](https://gobyexample.com/),
organized exactly like the original: one self-contained directory per
topic, each with a single source file and its own Makefile. No build
system, no package manager — plain `make` and one compiler.

The examples are written for **experienced Go programmers learning C++**.
Each file is commented with conventional C++ doc-comments — terse prose
that says what the code does — and they call out the places where the two
languages' philosophies genuinely diverge: GC vs ownership, error values
vs exceptions, goroutines vs OS threads, struct tags vs hand-written
marshalling, and the many things Go's standard library does that C++'s
does not (base64, JSON, HTTP, hashing, threads' coordination primitives —
much of the concurrency in these examples is hand-rolled, and the
hand-rolling is itself the lesson).

## Quick start

```console
$ cd HelloWorld
$ make run
hello world
```

Requirements: a C++17 compiler (GCC ≥ 7 or Clang ≥ 5 — any recent Linux
toolchain or macOS with the Xcode command-line tools), `make`, and —
only for topics with third-party dependencies — `git`/`curl` and network
access, once.

## Repository layout

```text
cpp-by-example/
├── README.md
├── .gitignore
├── site/                   <- local web server (Go): browse like gobyexample.com
└── HelloWorld/             <- one directory per topic, CamelCase
    ├── HelloWorld.cpp        <- the example, self-contained
    └── Makefile              <- standalone build for this topic only
```

Conventions:

- **Directory name**: CamelCase, no spaces (`HelloWorld`, `IfElse`,
  `For`), mirroring the gobyexample topic name.
- **Source file**: the topic directory's name + `.cpp`. One file per
  topic — copy the directory anywhere and it still builds, like copying
  one snippet from gobyexample.com.
- **Makefile**: every topic has its own. There is intentionally **no
  top-level Makefile**; each example builds and runs standalone.

## Build targets

Every topic directory supports the same small interface:

| Command           | What it does                                            |
|-------------------|---------------------------------------------------------|
| `make`            | Compile the binary (alias of `make all`)                |
| `make run`        | Always rebuild, then execute; `ARGS="…"` passes argv    |
| `make test`       | Run with self-test / demo inputs (alias for `run` on most topics) |
| `make clean`      | Remove the compiled binary and its macOS `.dSYM`        |
| `make deps`       | (dependency topics) fetch third-party code into `deps/` |
| `make clean-deps` | (dependency topics) remove `deps/`                      |

Key properties, kept uniform across all 85 Makefiles:

- `-std=c++17`, `-Wall -Wextra -Werror` — example code must compile clean.
- Portable macOS + Linux: `uname -s` picks `clang++` on Darwin, `g++`
  elsewhere; override with `make CXX=…`. No OS-specific flags, no
  Dockerfile — portability lives entirely in the Makefile.
- `run`/`test`/`bench` **always rebuild** (`$(MAKE) -B`) before
  executing: this folder may be shared between a Mac and a Linux box,
  and a stale foreign-architecture binary fails with a confusing shell
  error, not a clean one. Build what you run.
- Topics using `std::thread` add `LDLIBS := -pthread`.
- Third-party code is fetched into `deps/` (gitignored) at build time
  and included with `-isystem`, so vendor headers never trip `-Werror`.

## Browsing in the browser

`site/` is a small Go program that renders every topic in the browser,
in the gobyexample.com style: `//` comment blocks become the prose
column, code is syntax-highlighted with [chroma](https://github.com/alecthomas/chroma)
(styled by gobyexample.com's own stylesheet), and each page carries a
**▶ Run** button that rebuilds and executes the example, streaming its
output into the program-output pane.

```console
$ cd site
$ make start          # build & start in background on http://127.0.0.1:8080/
$ make open           # optional: open in default browser
$ make stop           # stop the background server (or `make run` for foreground)
```

(Requires Go 1.25+ — chroma v2's minimum. Pin an older chroma in
`site/go.mod` if you're stuck on an older toolchain.)

How it works:

- **Topic order** comes from the Topics table below — reorder the
  README, the site follows. Single source of truth.
- **Captured outputs** are cached per machine in `.site-cache/`
  (gitignored) and refreshed whenever a topic's sources change; force a
  full re-run with `go run . -regen`.
- **Run always rebuilds** (`make clean test`): this folder may be
  shared between a Mac and a Linux box, and a foreign-architecture
  binary fails with a confusing shell error, not a clean one. Build
  what you run.
- **Server & signal topics** (TcpServer, HttpServer, Signals) render
  their `--selftest` output and point to `make run` in a terminal for
  the interactive experience.

## Topics

All 85 gobyexample topics, in the original's listing order.
"Library" marks the examples where the C++ standard library lacks the
feature entirely and a real third-party library fills the gap.

| gobyexample | Directory | Notes |
|---|---|---|
| [hello-world](https://gobyexample.com/hello-world) | [HelloWorld](HelloWorld/) | `std::cout << … << endl` ≈ `fmt.Println`; `main`'s return ≈ `os.Exit`'s argument |
| [values](https://gobyexample.com/values) | [Values](Values/) | typed literals; `auto` ≈ `:=` |
| [variables](https://gobyexample.com/variables) | [Variables](Variables/) | uninitialized locals are INDETERMINATE — Go's zero values have no C++ equivalent |
| [constants](https://gobyexample.com/constants) | [Constants](Constants/) | `const`/`constexpr` vs Go `const`; `enum` ≈ `iota` |
| [for](https://gobyexample.com/for) | [For](For/) | the three loop forms + range-for; labeled-continue lesson |
| [if-else](https://gobyexample.com/if-else) | [IfElse](IfElse/) | C++17 if-with-initializer == Go's `if v := f(); ok` trick |
| [switch](https://gobyexample.com/switch) | [Switch](Switch/) | mandatory `break`; tagless switch → if-chain; type switch = `variant` + `visit` |
| [arrays](https://gobyexample.com/arrays) | [Arrays](Arrays/) | `std::array` (fixed) + `std::vector` (dynamic) ≈ Go's `[N]T`/`[]T` split |
| [slices](https://gobyexample.com/slices) | [Slices](Slices/) | vector vs slice-views; `s[2:5]` is a COPY in C++17 (`span` caveat) |
| [maps](https://gobyexample.com/maps) | [Maps](Maps/) | `unordered_map`; the `operator[]` insert-on-read footgun demoed |
| [functions](https://gobyexample.com/functions) | [Functions](Functions/) | callbacks, recursion, and `shared_ptr` closure capture vs dangling `[&]` |
| [multiple-return-values](https://gobyexample.com/multiple-return-values) | [MultipleReturnValues](MultipleReturnValues/) | `tuple` + structured bindings; blank-identifier analogue |
| [variadic-functions](https://gobyexample.com/variadic-functions) | [VariadicFunctions](VariadicFunctions/) | init_list/pack/vector routes — `sum(nums...)` spread has NO C++17 form |
| [closures](https://gobyexample.com/closures) | [Closures](Closures/) | lambda capture list ≈ Go's automatic capture; `shared_ptr` vs Go escape analysis |
| [recursion](https://gobyexample.com/recursion) | [Recursion](Recursion/) | `std::function` self-reference == Go's `var fib func`; Y-combinator bonus |
| [range-over-built-in-types](https://gobyexample.com/range-over-built-in-types) | [RangeOverBuiltInTypes](RangeOverBuiltInTypes/) | range-for + structured bindings; bytes-vs-runes caveat |
| [pointers](https://gobyexample.com/pointers) | [Pointers](Pointers/) | zeroval/zeroptr identical — plus the dangling-pointer bug Go can't express |
| [strings-and-runes](https://gobyexample.com/strings-and-runes) | [StringsAndRunes](StringsAndRunes/) | hand-rolled UTF-8 decoder == `utf8.DecodeRuneInString`; the range-bytes trap |
| [structs](https://gobyexample.com/structs) | [Structs](Structs/) | aggregate initialization; `operator<<` ≈ `fmt` `%v`; deep-copy vs Go aliasing |
| [methods](https://gobyexample.com/methods) | [Methods](Methods/) | receivers vs `this`; pointer vs value receiver semantics |
| [interfaces](https://gobyexample.com/interfaces) | [Interfaces](Interfaces/) | abstract class vs Go's implicit satisfaction; the virtual-dtor tax |
| [enums](https://gobyexample.com/enums) | [Enums](Enums/) | `enum class` + `-Wswitch` exhaustiveness ≈ the safety `iota` promises |
| [struct-embedding](https://gobyexample.com/struct-embedding) | [StructEmbedding](StructEmbedding/) | public inheritance + explicit base lists; the dual-inheritance ambiguity demoed |
| [generics](https://gobyexample.com/generics) | [Generics](Generics/) | templates + `static_assert` ≈ constraints; deduction traps |
| [range-over-iterators](https://gobyexample.com/range-over-iterators) | [RangeOverIterators](RangeOverIterators/) | push `forEach` == `iter.Seq` yield; classic pull iterator too |
| [errors](https://gobyexample.com/errors) | [Errors](Errors/) | `runtime_error` ≈ `errors.New`; `catch` ≈ `errors.As` |
| [custom-errors](https://gobyexample.com/custom-errors) | [CustomErrors](CustomErrors/) | exception subclass ≈ error-interface types; `catch` ≈ `errors.As` |
| [goroutines](https://gobyexample.com/goroutines) | [Goroutines](Goroutines/) | `std::thread` reality vs goroutine magic |
| [channels](https://gobyexample.com/channels) | [Channels](Channels/) | hand-rolled `Channel<T>` from mutex + condition_variable — Go's biggest head start |
| [channel-buffering](https://gobyexample.com/channel-buffering) | [ChannelBuffering](ChannelBuffering/) | hand-rolled `Channel<T>` with capacity ≈ `make(chan T, n)` |
| [channel-synchronization](https://gobyexample.com/channel-synchronization) | [ChannelSynchronization](ChannelSynchronization/) | done-channel receive ≈ the one-channel ancestor of `wg.Wait()` |
| [channel-directions](https://gobyexample.com/channel-directions) | [ChannelDirections](ChannelDirections/) | `chan<-`/`<-chan` ≈ send/recv views — wrong-way use is a compile error in both |
| [select](https://gobyexample.com/select) | [Select](Select/) | poll-based select; "wait on N condvars" is the stdlib hole |
| [timeouts](https://gobyexample.com/timeouts) | [Timeouts](Timeouts/) | `cv::wait_for` IS `time.After` (without the goroutine leak) — both versions shown |
| [non-blocking-channel-operations](https://gobyexample.com/non-blocking-channel-operations) | [NonBlockingChannelOperations](NonBlockingChannelOperations/) | `try_send`/`try_receive` == `select` + `default`; true rendezvous |
| [closing-channels](https://gobyexample.com/closing-channels) | [ClosingChannels](ClosingChannels/) | `close()` + drain loop ≈ `for i := range jobs` |
| [range-over-channels](https://gobyexample.com/range-over-channels) | [RangeOverChannels](RangeOverChannels/) | drain-on-close `receive()`; the `while (auto v = ch.receive())` loop |
| [timers](https://gobyexample.com/timers) | [Timers](Timers/) | Timer class; `stop()`'s bool = who-won-the-race; `wait_until` = `<-timer.C` |
| [tickers](https://gobyexample.com/tickers) | [Tickers](Tickers/) | ticker thread, `sleep_until` (no drift); drain-on-stop note |
| [worker-pools](https://gobyexample.com/worker-pools) | [WorkerPools](WorkerPools/) | full `Channel<T>` (bounded, close, range-receive); the `cout`-atomicity lesson |
| [waitgroups](https://gobyexample.com/waitgroups) | [Waitgroups](Waitgroups/) | 20-line WaitGroup; the value-capture-vs-loop-variable lesson |
| [rate-limiting](https://gobyexample.com/rate-limiting) | [RateLimiting](RateLimiting/) | ticker thread (`sleep_until`, no drift); burst credit ×3 |
| [atomic-counters](https://gobyexample.com/atomic-counters) | [AtomicCounters](AtomicCounters/) | `std::atomic` ≈ `sync/atomic`; `std::thread` = real OS threads, no scheduler |
| [mutexes](https://gobyexample.com/mutexes) | [Mutexes](Mutexes/) | `lock_guard` makes `defer mu.Unlock()` unnecessary — you can't forget it |
| [stateful-goroutines](https://gobyexample.com/stateful-goroutines) | [StatefulGoroutines](StatefulGoroutines/) | actor pattern; `close()`-based shutdown drain (the bug Go's never-shutdown example hides) |
| [sorting](https://gobyexample.com/sorting) | [Sorting](Sorting/) | `std::sort`/`is_sorted`; partial-range sort |
| [sorting-by-functions](https://gobyexample.com/sorting-by-functions) | [SortingByFunctions](SortingByFunctions/) | bool strict-weak-order vs `cmp.Compare`; the `<=` UB trap |
| [panic](https://gobyexample.com/panic) | [Panic](Panic/) | `throw` + catch in `main` ≈ `panic` + `recover`; `terminate` vs exit 2 |
| [defer](https://gobyexample.com/defer) | [Defer](Defer/) | `ScopeGuard` ≈ `defer`; LIFO ordering verified |
| [recover](https://gobyexample.com/recover) | [Recover](Recover/) | destructors cannot swallow exceptions (standard rule) — `withRecover` wrapper |
| [string-functions](https://gobyexample.com/string-functions) | [StringFunctions](StringFunctions/) | `find`/`compare` members vs `strings` package; ASCII-only `toupper` caveat |
| [string-formatting](https://gobyexample.com/string-formatting) | [StringFormatting](StringFormatting/) | printf verbs byte-identical to `fmt`; `%v`/`%T`/`%q` have no C++ equivalent |
| [text-templates](https://gobyexample.com/text-templates) | [TextTemplates](TextTemplates/) | library: inja + nlohmann — stdlib has nothing close to `text/template` |
| [regular-expressions](https://gobyexample.com/regular-expressions) | [RegularExpressions](RegularExpressions/) | ⚠ `std::regex` is backtracking, NOT RE2 — perf note included |
| [json](https://gobyexample.com/json) | [Json](Json/) | library: nlohmann/json — stdlib has NO JSON |
| [xml](https://gobyexample.com/xml) | [Xml](Xml/) | library: pugixml — Go's struct tags become hand-written marshal/unmarshal |
| [time](https://gobyexample.com/time) | [Time](Time/) | C-time API under C++17 `chrono` — no calendar type before C++20 |
| [epoch](https://gobyexample.com/epoch) | [Epoch](Epoch/) | `chrono` + `strftime` (POSIX); C++20 `<chrono>` noted |
| [time-formatting-parsing](https://gobyexample.com/time-formatting-parsing) | [TimeFormattingParsing](TimeFormattingParsing/) | Go reference-layout ↔ strftime Rosetta table; `strptime` = POSIX |
| [random-numbers](https://gobyexample.com/random-numbers) | [RandomNumbers](RandomNumbers/) | `mt19937` + distribution split; seeded pair demo preserved |
| [number-parsing](https://gobyexample.com/number-parsing) | [NumberParsing](NumberParsing/) | `stoi`/`stod` throw; `from_chars` = Go's `(value, err)` shape — with a semantic-trap note |
| [url-parsing](https://gobyexample.com/url-parsing) | [UrlParsing](UrlParsing/) | hand-rolled RFC 3986 — stdlib has ZERO URL support |
| [sha256-hashes](https://gobyexample.com/sha256-hashes) | [Sha256Hashes](Sha256Hashes/) | library: Brad Conte public-domain sha256 — stdlib has NO hashing |
| [base64-encoding](https://gobyexample.com/base64-encoding) | [Base64Encoding](Base64Encoding/) | library: cppcodec — stdlib has NO base64/encoding |
| [reading-files](https://gobyexample.com/reading-files) | [ReadingFiles](ReadingFiles/) | `ifstream` + `seekg`; `make test` stages the input file |
| [writing-files](https://gobyexample.com/writing-files) | [WritingFiles](WritingFiles/) | `ofstream`; C++ streams are buffered BY DEFAULT (Go's `os.File` isn't); fsync ≠ flush |
| [line-filters](https://gobyexample.com/line-filters) | [LineFilters](LineFilters/) | `getline` loop == `bufio.Scanner`; pipe-stdin test recipe |
| [file-paths](https://gobyexample.com/file-paths) | [FilePaths](FilePaths/) | `std::filesystem::path` `operator/` ≈ `filepath.Join` |
| [directories](https://gobyexample.com/directories) | [Directories](Directories/) | `std::filesystem` + `mkdtemp` (POSIX) |
| [temporary-files-and-directories](https://gobyexample.com/temporary-files-and-directories) | [TemporaryFilesAndDirectories](TemporaryFilesAndDirectories/) | `mkstemp`/`mkdtemp` (`fs::unique_path` was REMOVED from C++17) |
| [embed-directive](https://gobyexample.com/embed-directive) | [EmbedDirective](EmbedDirective/) | **no standard equivalent exists** — file-read workaround shown |
| [testing-and-benchmarking](https://gobyexample.com/testing-and-benchmarking) | [TestingAndBenchmarking](TestingAndBenchmarking/) | 10-line go-test-style harness; table-driven ports 1:1; `make bench` |
| [command-line-arguments](https://gobyexample.com/command-line-arguments) | [CommandLineArguments](CommandLineArguments/) | `argc/argv` ≈ `os.Args` (inherited from C unchanged) |
| [command-line-flags](https://gobyexample.com/command-line-flags) | [CommandLineFlags](CommandLineFlags/) | library: cxxopts ≈ `flag` package |
| [command-line-subcommands](https://gobyexample.com/command-line-subcommands) | [CommandLineSubcommands](CommandLineSubcommands/) | hand-rolled dispatcher ≈ a slice of mini-flag-set structs |
| [environment-variables](https://gobyexample.com/environment-variables) | [EnvironmentVariables](EnvironmentVariables/) | `getenv`/`setenv` — POSIX, not stdlib |
| [logging](https://gobyexample.com/logging) | [Logging](Logging/) | hand-rolled logger — stdlib has NONE (C++20 `std::format` noted) |
| [http-client](https://gobyexample.com/http-client) | [HttpClient](HttpClient/) | library: cpp-httplib — stdlib has no HTTP |
| [http-server](https://gobyexample.com/http-server) | [HttpServer](HttpServer/) | library: cpp-httplib; `--selftest` serves and self-requests |
| [tcp-server](https://gobyexample.com/tcp-server) | [TcpServer](TcpServer/) | raw POSIX sockets; the `SO_REUSEADDR` line `net.Listen` sets invisibly |
| [context](https://gobyexample.com/context) | [Context](Context/) | hand-rolled Context — stdlib has none; `std::optional<time_point>` as the deadline ok-pattern |
| [spawning-processes](https://gobyexample.com/spawning-processes) | [SpawningProcesses](SpawningProcesses/) | `pipe`+`fork`+`dup2`+`execvp`+`waitpid`; exit-127 convention |
| [execing-processes](https://gobyexample.com/execing-processes) | [ExecingProcesses](ExecingProcesses/) | `execlp` — stdlib has NO exec/spawn at all |
| [signals](https://gobyexample.com/signals) | [Signals](Signals/) | `std::signal` + atomic flag; `--selftest` self-raises SIGINT |
| [exit](https://gobyexample.com/exit) | [Exit](Exit/) | `std::exit` skips destructors = `os.Exit` skips defers |

## Third-party libraries

The C++ standard library has no base64, crypto, hashing, JSON, XML, TLS,
HTTP, or URL parsing — Go's stdlib is vastly bigger in these areas. The
policy these examples follow:

- Use **real, well-known libraries**, fetched at build time by the
  topic's Makefile, never committed (`deps/` is gitignored).
- Every such example carries a comment naming the stdlib gap — the gap
  itself is a teaching point.
- **Concurrency is the exception**: channels, waitgroups, timers are
  hand-rolled from `mutex`/`condition_variable`/`thread` and duplicated
  standalone into each topic, because seeing the implementation *is*
  the lesson for a Go reader.

| Library | License | Fetched by | Used in |
|---|---|---|---|
| [cppcodec](https://github.com/tplgy/cppcodec) v0.2 | MIT | git clone | Base64Encoding |
| [cxxopts](https://github.com/jarro2783/cxxopts) v3.2.1 | MIT | git clone | CommandLineFlags |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) v0.16.0 | MIT | git clone | HttpClient, HttpServer |
| [nlohmann/json](https://github.com/nlohmann/json) v3.11.3 | MIT | curl (single header) | Json, TextTemplates |
| [inja](https://github.com/pantor/inja) v3.4.0 | MIT | curl (single header) | TextTemplates |
| [pugixml](https://github.com/zeux/pugixml) v1.14 | MIT | git clone + `-w`-compiled obj | Xml |
| [crypto-algorithms](https://github.com/B-Con/crypto-algorithms) sha256 (Brad Conte) | public domain | curl (two files) | Sha256Hashes |
| [chroma](https://github.com/alecthomas/chroma) v2 | MIT | Go module | site/ syntax highlighting (Go tooling, not an example) |

Dependencies are version-pinned and included via `-isystem` so vendor
headers are exempt from `-Werror` while project code stays strict.

## Adding a topic

1. Create `TopicName/TopicName.cpp` and copy an existing Makefile,
   changing only `TARGET`/`SRC`. Add `LDLIBS := -pthread` for threading
   topics; add a `deps` target for library topics (see AtomicCounters,
   Base64Encoding, and Json for the three Makefile variants).
2. Follow the comment style: a leading block saying what the example
   does, then terse prose comments beside the code — name the Go
   counterpart or the divergence only where it matters to the reader.
3. Verify: `make clean && make && make test` must pass with
   `-Wall -Wextra -Werror`, and output should match the corresponding
   gobyexample page.
4. No `.gitignore` edits are needed — topic binaries are ignored by
   structure (extensionless files at topic depth).

## Scope

This is a learning resource, deliberately kept small: no CMake, no
Dockerfile, no CI, no test frameworks, no shared headers between
topics. Each directory is a standalone artifact; treat them like the
pages of a book, not modules of a codebase. The one exception is
`site/` — the browsing tool, written in Go, which is tooling rather
than an example and is never built by any topic's Makefile.

## Attribution

Topic selection, structure, and subject matter follow
[Go by Example](https://gobyexample.com/) by John Arundel (CC BY 3.0).
The C++ code and all comments are original to this repository.
