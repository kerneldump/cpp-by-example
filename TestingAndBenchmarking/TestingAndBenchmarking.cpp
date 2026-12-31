// C++ has no built-in `go test` runner or standard testing package (projects
// typically use GoogleTest, Catch2, or Google Benchmark), but Go's unit-test,
// table-driven subtest, and microbenchmark patterns carry over directly with a
// small harness.
#include <chrono>
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

int IntMin(int a, int b) { return a < b ? a : b; }

// Minimal stand-in for `testing.T`: `trun` scopes a subtest name (`t.Run`) and
// `errorf` records a non-fatal failure (`t.Errorf`).
namespace harness {
int failures = 0;
std::string current;

void trun(const std::string& name, const std::function<void()>& fn) {
    current = name;
    fn();
    current.clear();
}
void errorf(const std::string& msg) {
    ++failures;
    std::cout << (current.empty() ? "" : current + ": ") << msg << "\n";
}
int report() {
    if (failures) { std::cout << "FAIL" << std::endl; return 1; }
    std::cout << "PASS" << std::endl;
    return 0;
}
}  // namespace harness

// Basic single-case unit test checking `IntMin(2, -2)`.
void TestIntMinBasic() {
    int ans = IntMin(2, -2);
    if (ans != -2) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "IntMin(2, -2) = %d; want -2", ans);
        harness::errorf(buf);
    }
}

// Table-driven test iterating over input/expected-output rows and running each
// case as a named subtest.
void TestIntMinTableDriven() {
    struct Test { int a, b, want; };
    std::vector<Test> tests = {
        {0, 1, 0}, {1, 0, 0}, {2, -2, -2}, {0, -1, -1}, {-1, 0, -1},
    };
    for (const Test& tt : tests) {
        char name[32];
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

// Simple benchmark loop using `steady_clock` and a `volatile` sink so `-O2`
// cannot dead-code-eliminate the `IntMin` call.
void BenchmarkIntMin() {
    constexpr int N = 100'000'000;
    volatile int sink = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) sink += IntMin(1, 2);
    auto t1 = std::chrono::steady_clock::now();
    double ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    std::printf("BenchmarkIntMin  %d  %.2f ns/op\n", N, ns / N);
    (void)sink;
}

// Without `go test` reflection to discover `Test*` functions automatically,
// `main` runs the suite (or `-bench`) directly.
int main(int argc, char** argv) {
    bool bench = argc > 1 && std::string(argv[1]) == "-bench";
    if (bench) { BenchmarkIntMin(); return 0; }
    TestIntMinBasic();
    TestIntMinTableDriven();
    return harness::report();
}
