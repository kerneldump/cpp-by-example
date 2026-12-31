// `std::atomic<T>` (`<atomic>`) is C++'s counterpart to Go's `sync/atomic`,
// compiling down to the same lock-free CPU instructions across OS threads.
#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    std::atomic<int> ops{0};

    // Launch 500 threads that each increment `ops` atomically. Unlike Go
    // closures, C++ lambdas explicitly list captured variables (`[&ops]`).
    constexpr int kNumGoroutines = 500;
    std::vector<std::thread> workers;
    workers.reserve(kNumGoroutines);

    for (int i = 0; i < kNumGoroutines; ++i) {
        workers.emplace_back([&ops] {
            ops.fetch_add(1);
        });
    }
    for (auto& t : workers) t.join();

    // `.load()` reads the atomic value explicitly (`atomic.LoadInt64`).
    std::cout << "counter: " << ops.load() << std::endl;

    // `std::atomic` also overloads `+=` and `++` directly on the atomic object.
    std::atomic<int> atomicCounter{0};
    atomicCounter += 1;
    int snapshot = atomicCounter.load();
    std::cout << "atomic counter: " << snapshot << std::endl;
}
