// TIMEOUTS — the gobyexample "Timeouts" page: a worker sleeping 2s, a
// select with `case <-time.After(1s)` → "timeout 1", then the 3s
// version printing "result 2".

// time.After = "a channel that receives once, at time T" — THE most
// idiomatic Go timeout (and a known footgun: the After goroutine leaks
// until it fires if the select took another branch). stdlib port
// options, best first:
//   1. condition_variable::wait_for — if the "channel" is a mutex+cv
//      queue, the timeout is FREE (one predicate, no second thread).
//   2. poll try_receive until deadline — what this file shows (matches
//      our Channel's shape and Go's structure line for line).
//   3. spawn an After-thread per select — faithful to time.After's
//      SEMANTICS including its leak (shown last, for the comparison).
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

using namespace std::chrono;

template <class T>
class Channel {
  public:
    bool try_send(T v) {
        std::lock_guard<std::mutex> lk(m_);
        q_.push_back(std::move(v));               // unbounded: senders
        cv_.notify_all();                         //  never block (Go's
        return true;                              //  c1 := make(…, 1))
    }
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front()); q_.pop_front();
        return v;
    }
    // THE port of `case <-time.After(d)` for option 1 — wait_for IS the
    // deadline, no helper thread, no leak:
    std::optional<T> receiveFor(duration<double, std::ratio<1>> d) {
        std::unique_lock<std::mutex> lk(m_);
        if (!cv_.wait_for(lk, d, [&] { return !q_.empty(); }))
            return std::nullopt;                  // timed out = After fired
        T v = std::move(q_.front()); q_.pop_front();
        return v;
    }
  private:
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

int main() {
    // ---- timeout 1: worker takes 2s, caller waits 1s → "timeout 1" ----
    Channel<std::string> c1;
    std::thread worker1([&] {                     // go func(){ Sleep(2s);
        std::this_thread::sleep_for(seconds(2));  //  c1 <- "result 1" }()
        c1.try_send("result 1");
    });
    // select { case res := <-c1: Println(res); case <-After(1s): … }
    // — option 2 (poll): the structure Go's select has, in a while:
    auto deadline = steady_clock::now() + seconds(1);
    bool printed = false;
    while (steady_clock::now() < deadline) {
        if (auto res = c1.try_receive()) { std::cout << *res << std::endl;
                                           printed = true; break; }
        std::this_thread::sleep_for(milliseconds(1));
    }
    if (!printed) std::cout << "timeout 1" << std::endl;

    // ---- timeout 2: same worker, caller waits 3s → "result 2" ----
    Channel<std::string> c2;
    std::thread worker2([&] {
        std::this_thread::sleep_for(seconds(2));
        c2.try_send("result 2");
    });
    // — option 1 (wait_for): the whole select collapses to ONE call:
    if (auto res = c2.receiveFor(seconds(3)))     // fires at ~2s, BEFORE
        std::cout << *res << std::endl;           //  the 3s deadline
    else
        std::cout << "timeout 2" << std::endl;

    worker1.join();     // the 2s workers finish regardless — in Go too
    worker2.join();     //  (the goroutine wasn't cancelled by the select)

    // The time.After leak, C++ edition. Pre-Go 1.23, `case <-time.After(1s)`
    // kept its timer live for up to 1s even when another branch won
    // (Go 1.23+ lets the GC reclaim unreferenced timers early; in C++
    // a spawned OS thread cannot be GC'd at all).
    // Option 3 below is that faithful port — a thread parked until T
    // nobody may read from again:
    {
        Channel<std::string> c3;
        std::thread after([&] {                   // time.After(2s) — the
            std::this_thread::sleep_for(seconds(2));   // leak shape: sleeps
            c3.try_send("late");                  //  EVEN IF select moved on
        });
        // "select" took the default branch immediately:
        std::cout << "(after-goroutine still parked for 2s — that's the "
                     "time.After leak)" << std::endl;
        after.join();                             // we must still collect
    }                                             //  the thread (Go's GC
                                                  //   collects it silently
                                                  //   when it finally fires)
    // The rule both languages converge on: in a LOOP, never spawn
    // After-per-iteration (Go: timer leak until fire; C++: thread-per-
    // iteration). Build ONE waiter and reuse it — wait_for's zero extra
    // threads is the version reviewers thank you for.
}
