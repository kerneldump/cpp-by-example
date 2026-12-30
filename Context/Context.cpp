// This example demonstrates CONTEXT — cancellation + request-scoped
// values — the gobyexample "Context" page.

// Go threads context.Context through every call as a cancellation
// token, deadline, and value bag. C++'s stdlib has NO equivalent —
// std::stop_token (C++20 std::jthread) is the closest, and it's still
// no values/deadlines. Below: a hand-rolled ~30-line Context showing
// the pattern is about DISCIPLINE (pass it down, poll Done()), not
// machinery. Threads here are OS threads (expensive) — Go's cheap
// goroutines + scheduler have no stdlib answer at all (see the
// goroutines topic for the std::thread reality).
#include <atomic>
#include <chrono>
#include <functional>
#include <iostream>
#include <optional>   // std::optional<T> ≈ Go's (T, bool) return
#include <string>
#include <thread>
#include <unordered_map>

class Context {
public:
    // context.WithCancel(Background()): everyone shares one token.
    // Cancellation is COOPERATIVE: cancel() flips a flag; long-running
    // code must CHECK it (Go's <-ctx.Done()) — nothing can preempt it.
    void cancel() { cancelled_ = true; }
    bool done() const {
        if (cancelled_) return true;
        // Deadline: WithTimeout stamps a time point; done() checks it.
        // (Go's timer machinery wakes the select for you; we poll.)
        if (deadline_ && std::chrono::steady_clock::now() >= *deadline_) return true;
        return false;
    }

    // context.WithValue(parent, key, val): request-scoped metadata.
    // Go type-checks keys via a private key type; a string map is our
    // unsafer shortcut (typos compile fine — Go at least warned you).
    void set(const std::string& key, const std::string& val) { values_[key] = val; }
    const std::string* value(const std::string& key) const {
        auto it = values_.find(key);
        return it == values_.end() ? nullptr : &it->second;   // ctx.Value(k)
    }

    void setTimeout(std::chrono::milliseconds d) {
        deadline_ = std::chrono::steady_clock::now() + d;
    }

private:
    std::atomic<bool> cancelled_{false};
    std::unordered_map<std::string, std::string> values_;
    // std::optional<time_point> = WithTimeout's deadline; empty = no deadline.
    std::optional<std::chrono::time_point<std::chrono::steady_clock>> deadline_;
};

void worker(Context& ctx) {
    std::cout << "starting worker" << std::endl;
    // Go:   select { case <-ctx.Done(): return false; case <-time.After(...): return true }
    // Our select: poll done() every 10ms next to the "work" timer.
    for (int i = 0; i < 20; ++i) {           // work would take 200ms...
        if (ctx.done()) {
            std::cout << "worker returning due to context canceled" << std::endl;
            return;                           // ...but the context beats it
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::cout << "worker finished the job" << std::endl;
}

int main() {
    auto start = std::chrono::steady_clock::now();

    // Go:   ctx, cancel := context.WithTimeout(context.Background(), 50*time.Millisecond)
    //       defer cancel()
    Context ctx;
    ctx.setTimeout(std::chrono::milliseconds(50));
    ctx.set("requestID", "12345");            // WithValue
    // In C++ the `defer cancel()` becomes... just cancel() at the end;
    // no scope guard needed for a plain flag. (See the Defer topic for
    // what a real resource's deferred cleanup looks like.)

    // Simulate the request handler that owns the timeout budget.
    // (Printed BEFORE spawning so the demo output is deterministic —
    //  two goroutines sharing stdout interleave in real life too, and
    //  Go's os.Stdout has the same race; proper answer is a mutex, or
    //  channels funneling log lines to one printer.)
    std::cout << "starting request with id " << *ctx.value("requestID") << std::endl;

    // Go:   go worker(ctx)   — the context rides along; every callee
    // takes ctx as its FIRST parameter. That convention is the whole
    // feature: no hidden globals, cancellation flows down the stack.
    std::thread t(worker, std::ref(ctx));

    t.join();                                  // wait for worker (Go: wg/WaitGroup)

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();
    std::cout << "done, took " << ms << "ms" << std::endl;
    // Expected: the worker bails at ~50ms (deadline), not ~200ms (job).
    //
    // What the stdlib NEVER gives you: context hierarchies (child
    // cancel propagates, parent unaffected), WithValue's immutability,
    // timers that WAKE select instead of polling. Concurrency libs
    // (absl::CancellationRegistry, folly::CancellationToken) are the
    // third-party answer when you need Go's full picture.
}
