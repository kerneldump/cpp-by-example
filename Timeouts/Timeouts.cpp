// `case <-time.After(d)` adds a deadline branch to a select. For a
// mutex-and-queue channel, `std::condition_variable::wait_for` is that
// deadline for free: this example shows the polling port, the one-call
// `wait_for` port, and a faithful port of `time.After` itself.
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

using namespace std::chrono;

// The same `Channel<T>` as the other channel topics, specialized for the
// timeout cases.
template <class T>
class Channel {
  public:
    // The queue is unbounded, so senders never block; this stands in for
    // Go's buffered `c1 := make(chan string, 1)`.
    bool try_send(T v) {
        std::lock_guard<std::mutex> lk(m_);
        q_.push_back(std::move(v));
        cv_.notify_all();
        return true;
    }

    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front());
        q_.pop_front();
        return v;
    }

    // The port of `case <-time.After(d)`: `wait_for` is the deadline — no
    // helper thread, no leaked timer.
    std::optional<T> receiveFor(duration<double, std::ratio<1>> d) {
        std::unique_lock<std::mutex> lk(m_);
        if (!cv_.wait_for(lk, d, [&] { return !q_.empty(); }))
            return std::nullopt;
        T v = std::move(q_.front());
        q_.pop_front();
        return v;
    }

  private:
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

int main() {
    // First case: the caller waits 1s while the worker sleeps 2s, so the
    // deadline branch wins and prints "timeout 1".
    Channel<std::string> c1;
    std::thread worker1([&] {
        std::this_thread::sleep_for(seconds(2));
        c1.try_send("result 1");
    });
    auto deadline = steady_clock::now() + seconds(1);
    bool printed = false;
    while (steady_clock::now() < deadline) {
        if (auto res = c1.try_receive()) {
            std::cout << *res << std::endl;
            printed = true;
            break;
        }
        std::this_thread::sleep_for(milliseconds(1));
    }
    if (!printed) std::cout << "timeout 1" << std::endl;

    // Second case: the caller waits 3s, the value arrives at ~2s, and the
    // whole select collapses to a single `receiveFor` call.
    Channel<std::string> c2;
    std::thread worker2([&] {
        std::this_thread::sleep_for(seconds(2));
        c2.try_send("result 2");
    });
    if (auto res = c2.receiveFor(seconds(3)))
        std::cout << *res << std::endl;
    else
        std::cout << "timeout 2" << std::endl;

    // The workers finish their sleeps regardless: a select that moved on
    // cancels neither the goroutine nor the thread.
    worker1.join();
    worker2.join();

    // A faithful port of pre-Go-1.23 `time.After`: the timer stays alive
    // until it fires even though the select took another branch. Go 1.23+
    // lets the garbage collector reclaim unreferenced timers early; an OS
    // thread cannot be collected, so it must be joined. In a loop, reuse
    // one waiter rather than spawning one per iteration.
    {
        Channel<std::string> c3;
        std::thread after([&] {
            std::this_thread::sleep_for(seconds(2));
            c3.try_send("late");
        });
        std::cout << "(after-goroutine still parked for 2s — that's the "
                     "time.After leak)" << std::endl;
        after.join();
    }
}
