// MUTEXES — the gobyexample "Mutexes" page (Container with sync.Mutex,
// Lock/defer Unlock, concurrent increments from several goroutines).

// The headline C++ feature this example teaches: std::lock_guard /
// std::scoped_lock — the RAII mutex wrapper that makes Go's
// `mu.Lock(); defer mu.Unlock()` idiom UNNECESSARY. In Go you must
// remember the defer; in C++ the unlock IS the destructor — you can't
// forget it (the classic example of RAII beating defer).
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Container {
    // Go: mu sync.Mutex — zero value usable. C++: std::mutex is
    // likewise default-constructed and ready — same property, same reason.
    std::mutex mu;
    std::map<std::string, int> counters;   // std::map: deterministic order
                                           // (Go's map is unordered; see Maps)

    // Go:   func (c *Container) inc(name string) {
    //           c.mu.Lock(); defer c.mu.Unlock(); c.counters[name]++ }
    void inc(const std::string& name) {
        // THE idiom — two lines become one:
        //   lock_guard: locks NOW, unlocks in its destructor (scope exit).
        //   scoped_lock: same, and can lock MULTIPLE mutexes deadlock-free
        //   (std::scoped_lock l(mu1, mu2) — Go has no such helper).
        // Forgetting Unlock is impossible; in Go, forgetting the defer is
        // the #1 mutex bug (and Go's race detector exists because of it).
        std::lock_guard<std::mutex> lock(mu);   // mu.Lock()
        counters[name]++;                        // unlock happens at }
    }

    // Reading shared state needs the lock TOO — a mutex only means
    // something if every accessor takes it (both languages: a "mostly
    // locked" map is still a data race; C++'s -fsanitize=thread is the
    // race detector's cousin, run via make CXXFLAGS+=-fsanitize=thread).
    int value(const std::string& name) {
        std::lock_guard<std::mutex> lock(mu);
        return counters[name];
    }
};

int main() {
    Container c;
    c.counters["a"] = 0;                    // Go: counters: map[string]int{"a":0,"b":0}
    c.counters["b"] = 0;

    // Go:   var wg sync.WaitGroup; wg.Add(3); go doIncrement(...); wg.Wait()
    // C++:  collect threads, join (see Goroutines for the full story).
    auto doIncrement = [&c](const std::string& name, int n) {
        for (int i = 0; i < n; ++i) c.inc(name);
    };

    std::vector<std::thread> ts;
    ts.emplace_back(doIncrement, "a", 10000);   // go doIncrement("a", 10000)
    ts.emplace_back(doIncrement, "a", 10000);   // go doIncrement("a", 10000)
    ts.emplace_back(doIncrement, "b", 10000);   // go doIncrement("b", 10000)
    for (auto& t : ts) t.join();                 // wg.Wait()

    // Without the mutex this number would be < 30000 (lost updates from
    // the read-modify-write race). With it: exactly right. The Go page's
    // comment "Counter should be X, it is: Y" — same verdict:
    std::cout << "a should be 20000, it is: " << c.value("a") << std::endl;
    std::cout << "b should be 10000, it is: " << c.value("b") << std::endl;

    // Go's zero-value-usable mutex == std::mutex default ctor. The one
    // thing Go lets you that std::mutex doesn't: copying a Container
    // holding a locked Go mutex is UB-adjacent but COMPILES; copying a
    // std::mutex is a COMPILE ERROR (deleted copy ctor) — C++ closes
    // the "mutex moved while locked" class of bugs at compile time.
}
