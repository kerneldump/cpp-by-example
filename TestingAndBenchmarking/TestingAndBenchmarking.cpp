// TESTING AND BENCHMARKING — the gobyexample page: IntMin + go test's
// three faces: basic test (t.Errorf), TABLE-DRIVEN test with t.Run
// subtests, and BenchmarkIntMin with b.Loop().

// The stdlib has NO test framework (there is no `go test` — no build
// tool that discovers Test* functions and runs them). Production C++
// uses GoogleTest/Catch2 — fetched exactly like the Json topic's
// header. But the gobyexample lesson is the TABLE-DRIVEN PATTERN
// itself, and that is 10 lines of hand-rolled harness — which is what
// this topic ships (and why this repo's Makefiles needed no deps until
// now: every other topic's make test IS this pattern).
#include <chrono>
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// ---- the "code under test" — Go: func IntMin(a, b int) int ----
int IntMin(int a, int b) { return a < b ? a : b; }

// ---- the 10-line go test stand-in ----
namespace harness {
int failures = 0;                       // t.Errorf tally → exit code
std::string current;                    // subtest name for messages

void trun(const std::string& name, const std::function<void()>& fn) {
    current = name;                     // t.Run(name, func(t *testing.T))
    fn();
    current.clear();
}
void errorf(const std::string& msg) {   // t.Errorf — records, keeps going
    ++failures;
    std::cout << (current.empty() ? "" : current + ": ") << msg << "\n";
}
int report() {                          // go test's final verdict line
    if (failures) { std::cout << "FAIL" << std::endl; return 1; }
    std::cout << "PASS" << std::endl;
    return 0;
}
}  // namespace harness

// ---- TestIntMinBasic — the direct port, t.Errorf and all ----
void TestIntMinBasic() {
    int ans = IntMin(2, -2);
    // Go: t.Errorf("IntMin(2, -2) = %d; want -2", ans)
    if (ans != -2) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "IntMin(2, -2) = %d; want -2", ans);
        harness::errorf(buf);
    }
}

// ---- TestIntMinTableDriven — THE pattern this page exists to teach ----
// Go's table:
//   var tests = []struct{ a, b, want int }{ {0,1,0}, {1,0,0}, {2,-2,-2}, … }
//   for _, tt := range tests { t.Run(name, func(t *testing.T){ … }) }
// The C++ table is a vector of a local struct; the subtest loop is the
// same three lines (this exact shape — data table + loop — is why Go
// programmers call the style table-driven; C++ arrived at it via
// parameterized tests decades earlier):
void TestIntMinTableDriven() {
    struct Test { int a, b, want; };
    std::vector<Test> tests = {
        {0, 1, 0}, {1, 0, 0}, {2, -2, -2}, {0, -1, -1}, {-1, 0, -1},
    };
    for (const Test& tt : tests) {
        char name[32];                  // Go: fmt.Sprintf("%d,%d", tt.a, tt.b)
        std::snprintf(name, sizeof name, "%d,%d", tt.a, tt.b);
        harness::trun(name, [&] {
            int ans = IntMin(tt.a, tt.b);
            if (ans != tt.want) {
                char msg[64];
                std::snprintf(msg, sizeof msg, "got %d, want %d", ans, tt.want);
                harness::errorf(msg);
            }
        });
    }
}

// ---- BenchmarkIntMin — Go's b.Loop() / b.N, by hand ----
// go test -bench=. auto-tunes N until the timer can resolve one call.
// The port: fixed N + chrono + a SINK the optimizer can't erase
// (volatile = "do not constant-fold this away", the poor man's
//  do_not_optimize; production: benchmark() from <benchmark> — still
//  not shipping in most stdlibs, hence this):
void BenchmarkIntMin() {
    constexpr int N = 100'000'000;
    volatile int sink = 0;              // defeats -O2 eating the loop
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) sink += IntMin(1, 2);   // b.Loop() body
    auto t1 = std::chrono::steady_clock::now();
    double ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    // Go's bench output format: BenchmarkIntMin-8  100000000  0.25 ns/op
    std::printf("BenchmarkIntMin  %d  %.2f ns/op\n", N, ns / N);
    (void)sink;
}

// Unlike `go test`, C++ has no built-in reflection to auto-discover `Test*`
// functions, so `main` invokes them directly (frameworks like GoogleTest use
// registration macros such as `TEST()` to populate a test list at startup).
int main(int argc, char** argv) {
    bool bench = argc > 1 && std::string(argv[1]) == "-bench";
    if (bench) { BenchmarkIntMin(); return 0; }
    TestIntMinBasic();
    TestIntMinTableDriven();
    return harness::report();
}

// What go test gives you for free that this file rebuilds by hand,
// ranked by how much it hurts:
//   1. discovery (Test* found automatically) — macros/registration in C++
//   2. go test ./... (whole-repo runner)       — CMake/ctest/Makefile
//   3. bench auto-tuning (b.N)                 — fixed N here (fine for
//                                                ns-scale; wrong for µs+)
//   4. -race under tests                       — ThreadSanitizer: compile
//                                                with -fsanitize=thread
//   The pattern that mattered (the TABLE) survived the port perfectly —
//   it was never about the tooling.
