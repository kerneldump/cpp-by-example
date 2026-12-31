// `select` blocks on multiple channels and proceeds with whichever case is
// ready first. A condition variable waits on a single predicate, so the
// standard library has no "wake on either channel" call: this port polls
// `try_receive` on both channels until one has a value.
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

// The same `Channel<T>` as the other channel topics, with `try_receive` —
// the non-blocking probe a select case needs.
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

    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> l(m_);
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }

    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

    // Accessors for the shared-condition-variable alternative, in which
    // all channels share one mutex and one wait queue (unused here).
    std::mutex& mtx() { return m_; }
    std::condition_variable& cv() { return notEmpty_; }

  private:
    std::deque<T> buf_;
    size_t cap_;
    bool closed_ = false;
    std::mutex m_;
    std::condition_variable notEmpty_, notFull_;
};

// The port of `select { case msg1 := <-c1: ... case msg2 := <-c2: ... }`:
// blocks until either channel holds a value and returns the channel number
// with it. Go picks randomly among ready cases; this loop always probes `c1`
// first, and the deadline bounds the poll if no sender ever runs.
template <typename T>
std::pair<int, T> select2(Channel<T>& c1, Channel<T>& c2) {
    using clock = std::chrono::steady_clock;
    auto deadline = clock::now() + std::chrono::seconds(5);
    while (true) {
        if (auto v = c1.try_receive()) return {1, *v};
        if (auto v = c2.try_receive()) return {2, *v};
        if (clock::now() > deadline) throw std::runtime_error("no case ready");
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

int main() {
    Channel<std::string> c1;
    Channel<std::string> c2;

    std::thread t1([&] {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        c1.send("one");
    });
    std::thread t2([&] {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        c2.send("two");
    });

    // Both sleeps run concurrently, so the two lines print about one second
    // apart.
    for (int i = 0; i < 2; ++i) {
        auto [which, msg] = select2(c1, c2);
        (void)which;
        std::cout << "received " << msg << std::endl;
    }

    t1.join();
    t2.join();
}
