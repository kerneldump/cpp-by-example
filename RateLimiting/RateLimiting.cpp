// Rate limiting with two channels and a timer: queued requests are each
// released when a token arrives on a `limiter` channel fed at a fixed
// interval. Go's `time.Tick` runs on the runtime's timer heap; the C++
// standard library has no scheduler to run it for you, so each limiter
// owns a thread that sleeps to the next exact deadline.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <thread>

using clock_type = std::chrono::steady_clock;
using tp = clock_type::time_point;
using ms = std::chrono::milliseconds;

// The same `Channel<T>` as the other channel topics, with `try_send` for
// the non-blocking case.
template <typename T>
class Channel {
  public:
    explicit Channel(size_t capacity = 1) : cap_(capacity ? capacity : 1) {}

    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }

    // Drops the value instead of blocking when the buffer is full or the
    // channel is closed.
    bool try_send(T v) {
        std::lock_guard<std::mutex> l(m_);
        if (closed_ || buf_.size() >= cap_) return false;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
        return true;
    }

    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

  private:
    std::deque<T> buf_;
    size_t cap_;
    bool closed_ = false;
    std::mutex m_;
    std::condition_variable notEmpty_, notFull_;
};

int main() {
    auto start = clock_type::now();

    // Steady rate: five queued requests, one token every 200ms.
    Channel<int> requests(5);
    for (int i = 1; i <= 5; ++i) requests.send(i);
    requests.close();

    Channel<tp> limiter(1);
    std::atomic<bool> stop1{false};

    // The ticker thread advances a fixed schedule and sleeps in 10ms chunks
    // so the stop flag acts within ~10ms rather than a full 200ms grace
    // period. `try_send` matches Go's `time.Tick` contract — a slow receiver
    // may drop tick values — and a blocking send here would deadlock
    // `join()` whenever main lagged a tick behind.
    std::thread tick1([&] {
        for (int i = 1; !stop1; ++i) {
            auto due = start + i * ms(200);
            while (clock_type::now() < due && !stop1)
                std::this_thread::sleep_for(ms(10));
            if (stop1) break;
            limiter.try_send(clock_type::now());
        }
    });

    // Each request blocks in `limiter.receive()` until its token arrives.
    while (auto req = requests.receive()) {
        limiter.receive();
        auto dt = clock_type::now() - start;
        auto elapsed = std::chrono::duration_cast<ms>(dt).count();
        std::cout << "request " << *req << " at +" << elapsed << "ms" << std::endl;
    }
    stop1 = true;
    tick1.join();

    // Bursty rate: three prepaid credits, then one token per 200ms.
    Channel<tp> bursty(3);
    for (int i = 0; i < 3; ++i) bursty.send(clock_type::now());

    Channel<int> requests2(5);
    for (int i = 1; i <= 5; ++i) requests2.send(i);
    requests2.close();

    auto start2 = clock_type::now();
    std::atomic<bool> stop2{false};

    // Go's refill goroutine blocks sending into a full channel; `try_send`
    // caps the burst credit strictly at 3 and can never hang `tick2.join()`.
    std::thread tick2([&] {
        for (int i = 1; !stop2; ++i) {
            auto due = start2 + i * ms(200);
            while (clock_type::now() < due && !stop2)
                std::this_thread::sleep_for(ms(10));
            if (stop2) break;
            bursty.try_send(clock_type::now());
        }
    });

    // The first three requests pass instantly on the prepaid credit; the
    // remaining two arrive about 200ms apart.
    while (auto req = requests2.receive()) {
        bursty.receive();
        auto e = std::chrono::duration_cast<ms>(clock_type::now() - start2).count();
        std::cout << "bursty request " << *req << " at +" << e << "ms" << std::endl;
    }
    stop2 = true;
    tick2.join();
}
