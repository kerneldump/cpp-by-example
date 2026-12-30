// RATE LIMITING — the gobyexample "Rate Limiting" page: requests
// buffered 5, a 200ms limiter channel, then burstyLimiter buffered 3.

// The Go mechanism is two channels and time.Tick; C++'s port is the
// same two Channels plus a timer thread (Go's time.Tick runs on the
// runtime's timer heap — C++ has no scheduler to run it for you, so a
// dedicated thread is the stdlib answer; async libraries replace it).
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <thread>

using clock_type = std::chrono::steady_clock;     // Go's monotonic clock
using tp = clock_type::time_point;
using ms = std::chrono::milliseconds;

template <typename T>
class Channel {                                   // the now-familiar channel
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
        T v = std::move(buf_.front()); buf_.pop_front();
        notFull_.notify_one();
        return v;
    }
    // Non-blocking send (Go: select { case ch <- v: default: }):
    bool try_send(T v) {
        std::lock_guard<std::mutex> l(m_);
        if (closed_ || buf_.size() >= cap_) return false;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
        return true;
    }
    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true; notEmpty_.notify_all(); notFull_.notify_all();
    }
private:
    std::deque<T> buf_; size_t cap_; bool closed_ = false;
    std::mutex m_; std::condition_variable notEmpty_, notFull_;
};

// Go:   limiter := time.Tick(200 * time.Millisecond)
// time.Tick = a goroutine on the runtime's timer heap feeding a
// channel. C++'s stdlib equivalent is a thread that sleeps_until the
// next exact deadline (no drift — the same self-correcting trick).
// Go's Tick self-cleans; we manage ours with a stop flag + join —
// the goroutine's "just ends when main returns" is a GC+runtime gift.

int main() {
    auto start = clock_type::now();

    // ---- steady rate: 1 request per 200ms ----
    // Go:   requests := make(chan int, 5); fill 1..5; close
    Channel<int> requests(5);
    for (int i = 1; i <= 5; ++i) requests.send(i);
    requests.close();

    // Go:   limiter := time.Tick(200 * time.Millisecond)
    Channel<tp> limiter(1);                       // Tick's channel is unbuffered
    std::atomic<bool> stop1{false};               // (our note* above, solved
    std::thread tick1([&] {                       //   honestly: stop flag)
        for (int i = 1; !stop1; ++i) {
            // Chunked sleep so stop1 takes effect in ~10ms, not after a
            // full 200ms grace iteration — and, unlike sleep_until,
            // interruptible when the process is shutting down.
            auto due = start + i * ms(200);
            while (clock_type::now() < due && !stop1)
                std::this_thread::sleep_for(ms(10));
            if (stop1) break;
            // try_send, NOT blocking send — this is literally Go's
            // time.Tick contract: “if the code executing in the
            // receiving for loop is slow, … the receiving goroutine may
            // drop tick values.” A BLOCKING send here deadlocked join()
            // whenever main lagged a tick behind (send #7 parked on a
            // full cap-1 bucket that would never drain — stop1 alone
            // cannot wake a condvar). Drop-the-tick matches Go AND
            // removes the hang: tick1 can never block.
            limiter.try_send(clock_type::now());
        }
    });

    // Go:   for req := range requests { <-limiter; fmt.Println("request", req, time.Now()) }
    while (auto req = requests.receive()) {
        limiter.receive();                        // <-limiter (blocks for token)
        auto elapsed = std::chrono::duration_cast<ms>(clock_type::now() - start).count();
        std::cout << "request " << *req << " at +" << elapsed << "ms" << std::endl;
    }
    stop1 = true; tick1.join();                   // Go's Tick goroutine ends

    // ---- bursty: allow 3 now, then 1 per 200ms ----
    // Go:   burstyLimiter := make(chan time.Time, 3); fill 3; goroutine
    //       refills every 200ms; 5 requests: 3 instant, then paced.
    Channel<tp> bursty(3);
    for (int i = 0; i < 3; ++i) bursty.send(clock_type::now());   // burst credit

    Channel<int> requests2(5);
    for (int i = 1; i <= 5; ++i) requests2.send(i);
    requests2.close();

    auto start2 = clock_type::now();              // burst starts its own clock
    std::atomic<bool> stop2{false};
    std::thread tick2([&] {
        for (int i = 1; !stop2; ++i) {
            auto due = start2 + i * ms(200);
            while (clock_type::now() < due && !stop2)   // chunked: stop2 in
                std::this_thread::sleep_for(ms(10));     //  ~10ms, not +200ms
            if (stop2) break;
            // Go's refill goroutine BLOCKS sending into a full limiter
            // (parking the goroutine = the credit-saturated behavior).
            // try_send + drop is the equivalent outcome without a park:
            // a token arriving into a full credit bucket is discarded
            // either way (Go parks, we drop; the CONSUMER-visible rate
            // is identical — and, unlike the old blocking send in tick1,
            // tick2 can never be stuck in join()). Note the difference
            // you'd document in a real design review:
            bursty.try_send(clock_type::now());
        }
    });

    while (auto req = requests2.receive()) {
        bursty.receive();                         // first 3: instant (credit),
        auto e = std::chrono::duration_cast<ms>(clock_type::now() - start2).count();
        std::cout << "bursty request " << *req << " at +" << e << "ms" << std::endl;
    }
    stop2 = true; tick2.join();

    // Expected shape (±scheduler slack): requests 1-3 at ~0ms, then
    // ~200ms apart. That's the burst demo landing: 3 free, then paced.
    //
    // The Go→C++ delta, distilled: time.Tick and the goroutine-per-tick
    // are FREE in Go (the runtime's timer heap does it); in C++ a thread
    // per limiter is the stdlib way — fine for tens of limiters, a
    // problem for thousands (that's when you reach for an event loop /
    // io_context family: timers without threads, Go's model rebuilt).
}
