// Go threads `context.Context` through call chains to carry cancellation
// signals, deadlines, and request-scoped values. C++17 has no built-in
// equivalent (C++20 adds `std::stop_token` for cooperative cancellation), so
// this example models the pattern explicitly.
#include <atomic>
#include <chrono>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>

// Cancellation is cooperative: `cancel()` or an expired deadline marks the
// context done, and workers poll `done()` at safe checkpoints.
class Context {
public:
    void cancel() { cancelled_ = true; }
    bool done() const {
        if (cancelled_) return true;
        if (deadline_ && std::chrono::steady_clock::now() >= *deadline_) return true;
        return false;
    }

    void set(const std::string& key, const std::string& val) { values_[key] = val; }
    const std::string* value(const std::string& key) const {
        auto it = values_.find(key);
        return it == values_.end() ? nullptr : &it->second;
    }

    void setTimeout(std::chrono::milliseconds d) {
        deadline_ = std::chrono::steady_clock::now() + d;
    }

private:
    std::atomic<bool> cancelled_{false};
    std::unordered_map<std::string, std::string> values_;
    std::optional<std::chrono::time_point<std::chrono::steady_clock>> deadline_;
};

// `worker` checks `ctx.done()` between 10ms steps and exits early when the
// timeout expires.
void worker(Context& ctx) {
    std::cout << "starting worker" << std::endl;
    for (int i = 0; i < 20; ++i) {
        if (ctx.done()) {
            std::cout << "worker returning due to context canceled" << std::endl;
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::cout << "worker finished the job" << std::endl;
}

int main() {
    auto start = std::chrono::steady_clock::now();

    // Configure a 50ms timeout and attach a request ID, analogous to
    // `context.WithTimeout` and `context.WithValue`.
    Context ctx;
    ctx.setTimeout(std::chrono::milliseconds(50));
    ctx.set("requestID", "12345");

    std::cout << "starting request with id " << *ctx.value("requestID") << std::endl;

    // Pass `ctx` down to the worker thread via `std::ref`; the 200ms job stops
    // near the 50ms deadline.
    std::thread t(worker, std::ref(ctx));
    t.join();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();
    std::cout << "done, took " << ms << "ms" << std::endl;
}
