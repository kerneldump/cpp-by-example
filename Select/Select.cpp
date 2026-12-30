// SELECT — the gobyexample "Select" page: two goroutines sending to
// c1 (after 1s) and c2 (after 2s); loop 2× select on both channels.

// The centerpiece Go concurrency primitive and C++'s biggest hole:
// select blocks on MULTIPLE channels at once — a condition variable
// waits on ONE mutex/predicate, so there is no single stdlib call that
// "wakes on either". Ports, honestly ranked: (1) poll try_receive
// (below — fine for teaching, burns a little CPU), (2) ONE shared
// mutex + one condvar for all channels (real libraries do this;
// select = wait on combined predicate), (3) an event loop. The lesson:
// select's "wait on N things" is free in Go because the runtime's
// scheduler parks a goroutine on ALL their wait queues at once —
// that IS the feature C++ stdlib doesn't hand you.
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

template <typename T>
class Channel {
public:
    explicit Channel(size_t capacity = 0) : cap_(capacity ? capacity : 1) {}
    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
    }
    std::optional<T> try_receive() {                // a select CASE is a
        std::lock_guard<std::mutex> l(m_);          //   non-blocking probe:
        if (buf_.empty()) return std::nullopt;      //   "ready?" = has item
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }
    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true; notEmpty_.notify_all(); notFull_.notify_all();
    }
    std::mutex& mtx() { return m_; }                // for the shared-cv
    std::condition_variable& cv() { return notEmpty_; }  //   upgrade (2)
private:
    std::deque<T> buf_; size_t cap_; bool closed_ = false;
    std::mutex m_; std::condition_variable notEmpty_, notFull_;
};

// select { case msg1 := <-c1: ... case msg2 := <-c2: ... }
// — the polling port. Blocks until EITHER channel has a value; returns
// which one and the value. (Go picks randomly among ready cases; we
// check c1 first — document the starvation risk for hot channels.)
template <typename T>
std::pair<int, T> select2(Channel<T>& c1, Channel<T>& c2) {
    using clock = std::chrono::steady_clock;
    auto deadline = clock::now() + std::chrono::seconds(5);   // panic guard
    while (true) {
        if (auto v = c1.try_receive()) return {1, *v};  // case msg1 := <-c1
        if (auto v = c2.try_receive()) return {2, *v};  // case msg2 := <-c2
        if (clock::now() > deadline) throw std::runtime_error("no case ready");
        std::this_thread::sleep_for(std::chrono::milliseconds(2));  // poll tick
    }
}

int main() {
    Channel<std::string> c1;                        // make(chan string)
    Channel<std::string> c2;                        // make(chan string)

    // go func() { time.Sleep(1s); c1 <- "one" }()
    std::thread t1([&] {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        c1.send("one");
    });
    // go func() { time.Sleep(2s); c2 <- "two" }()
    std::thread t2([&] {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        c2.send("two");
    });

    // for range 2 { select { case msg1 := <-c1: ...; case msg2 := <-c2: ... } }
    for (int i = 0; i < 2; ++i) {
        auto [which, msg] = select2(c1, c2);        // the select statement
        (void)which;                                // (Go knows the case by
        std::cout << "received " << msg << std::endl;//   variable; we'd use
    }                                               //   `which` to branch)

    t1.join(); t2.join();
    // Output: received one (~1s), received two (~1s later, ~2s total) —
    // both sleeps run concurrently, matching Go by Example's timing note.

    // select's full feature list vs what stdlib gives:
    //   - block on multiple channels  → POLLING (here) or shared cv (2)
    //   - time.After case (timeout)   → wait_for(pred, dur) per channel
    //   - default case (non-blocking) → try_receive (see NonBlocking topic)
    //   - send cases                  → try_send in the same poll loop
    //   - random fairness among ready → your code's problem
    // Every line above has a stdlib PART but no stdlib WHOLE. This is
    // why C++ concurrency libraries (boost.asio, folly, seastar) all
    // rebuild Go's scheduler, one coroutine at a time.
}
