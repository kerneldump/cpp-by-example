// To wait for multiple concurrent tasks to finish, we can build a `WaitGroup`
// around a mutex, condition variable, and thread list (C++20 also provides
// `std::latch` for one-shot countdown synchronization).
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

using namespace std::chrono;

// `WaitGroup` mirrors Go's `sync.WaitGroup`, including Go 1.25's `wg.Go`
// helper that increments the counter and launches the task together.
class WaitGroup {
  public:
    void add(int n = 1) {
        std::lock_guard<std::mutex> lk(m_);
        counter_ += n;
    }
    void done() {
        std::lock_guard<std::mutex> lk(m_);
        if (--counter_ < 0)
            std::abort();
        if (counter_ == 0)
            cv_.notify_all();
    }
    void wait() {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return counter_ == 0; });
        // Join the underlying OS threads outside the lock so their stack
        // frames finish unwinding before `wait()` returns to `main`.
        std::vector<std::thread> tails;
        tails.swap(threads_);
        lk.unlock();
        for (auto& t : tails) t.join();
    }
    void go(std::function<void()> fn) {
        add();
        std::lock_guard<std::mutex> lk(m_);
        threads_.emplace_back([this, fn = std::move(fn)] {
            fn();
            done();
        });
    }
    ~WaitGroup() {
        for (auto& t : threads_) {
            if (t.joinable()) t.join();
        }
    }

  private:
    std::mutex m_;
    std::condition_variable cv_;
    int counter_ = 0;
    std::vector<std::thread> threads_;
};

void worker(int id) {
    std::printf("Worker %d starting\n", id);
    std::this_thread::sleep_for(seconds(1));
    std::printf("Worker %d done\n", id);
}

int main() {
    WaitGroup wg;

    // Capture `i` by value (`[i]`) so each thread gets its own loop index
    // rather than sharing a reference to `i`.
    for (int i = 1; i <= 5; ++i) {
        wg.go([i] { worker(i); });
    }

    wg.wait();
    std::cout << "All workers done" << std::endl;
}
