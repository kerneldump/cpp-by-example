// Where Go pairs `mu.Lock()` with `defer mu.Unlock()`, C++ wraps `std::mutex`
// in `std::lock_guard` (or `std::scoped_lock` for multiple locks), releasing
// the mutex automatically when the guard leaves scope.
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Like `sync.Mutex`, `std::mutex` is non-copyable (enforced at compile time via
// a deleted copy constructor) and ready to use on default construction.
struct Container {
    std::mutex mu;
    std::map<std::string, int> counters;

    void inc(const std::string& name) {
        std::lock_guard<std::mutex> lock(mu);
        counters[name]++;
    }

    int value(const std::string& name) {
        std::lock_guard<std::mutex> lock(mu);
        return counters[name];
    }
};

int main() {
    Container c;
    c.counters["a"] = 0;
    c.counters["b"] = 0;

    auto doIncrement = [&c](const std::string& name, int n) {
        for (int i = 0; i < n; ++i) c.inc(name);
    };

    // Increment shared counters concurrently from three threads, then join.
    std::vector<std::thread> ts;
    ts.emplace_back(doIncrement, "a", 10000);
    ts.emplace_back(doIncrement, "a", 10000);
    ts.emplace_back(doIncrement, "b", 10000);
    for (auto& t : ts) t.join();

    std::cout << "a should be 20000, it is: " << c.value("a") << std::endl;
    std::cout << "b should be 10000, it is: " << c.value("b") << std::endl;
}
