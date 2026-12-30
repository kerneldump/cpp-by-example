// This example implements an atomic counter with multiple threads —
// the gobyexample "Atomic Counters" page. Go uses sync/atomic; C++
// spells the same thing std::atomic.

// No garbage collector means real threads: std::thread is Go's
// goroutine (minus the scheduler magic — these are OS threads, so
// linking needs -pthread; see the Makefile's LDLIBS).
#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    // Go:   var ops uint64;  var wg sync.WaitGroup
    // std::atomic gives lock-free increment/decrement/load just like
    // sync/atomic. Under the hood these compile to the same CPU
    // instructions (lock xadd on x86) as Go's atomics.
    std::atomic<int> ops{0};

    // Go's WaitGroup equivalent is a bit verbose in the stdlib
    // (mutex + condition variable, or std::jthread in C++20). The
    // idiomatic pattern: collect threads, then join() each — join()
    // blocks until that thread finishes, like wg.Wait().
    constexpr int kNumGoroutines = 500;  // yes, we keep the Go name :)
    std::vector<std::thread> workers;
    workers.reserve(kNumGoroutines);

    for (int i = 0; i < kNumGoroutines; ++i) {
        // The lambda body is the goroutine's function. `[&ops]` captures
        // ops BY REFERENCE so the body can call it — Go closures capture
        // free variables silently; C++ lambdas must be TOLD what to take
        // (`[]` would capture nothing and `ops` wouldn't name anything here).
        workers.emplace_back([&ops] {
            ops.fetch_add(1);  // atomic AddInt64(&ops, 1)
        });
    }
    for (auto& t : workers) t.join();  // wg.Wait(), spelled one join per thread

    // Go:   fmt.Println("counter:", ops)  (after wg.Wait())
    // Reading an atomic needs an explicit load(); plain `ops` works too
    // via an implicit conversion, but .load() says "this is atomic".
    std::cout << "counter: " << ops.load() << std::endl;

    // The second half of the Go example uses the free-function style
    // (atomic.AddInt64). C++ has no separate free functions — the same
    // std::atomic type carries operator++ etc.:
    std::atomic<int> atomicCounter{0};
    atomicCounter += 1;          // atomic.AddInt64(&p, 1)
    int snapshot = atomicCounter.load();  // atomic.LoadInt64(&p)
    std::cout << "atomic counter: " << snapshot << std::endl;
}
