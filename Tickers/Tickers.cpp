// TICKERS — the gobyexample "Tickers" page: time.NewTicker(500ms), the
// select on done/ticker.C, ticker.Stop(), "Ticker stopped".

// stdlib holes stacked: no Ticker (time.Tick didn't make the standard),
// no select — the port is a ticker THREAD pushing timestamps onto a
// Channel + a consumer polling both queues (the Select topic's
// mechanism, now with a second reason to exist). Compare with
// Timers: ticker = repeat, timer = once; both stop() the same way.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <ctime>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

using namespace std::chrono;

template <class T>
class Channel {                                 // our usual rendezvous-ish
  public:                                       // Channel (Select topic):
    bool try_send(T v) {                        //  cap 256 so the ticker
        std::lock_guard<std::mutex> lk(m_);     //  thread never blocks
        if (q_.size() >= 256) return false;
        q_.push_back(std::move(v));
        cv_.notify_one();
        return true;
    }
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front()); q_.pop_front();
        return v;
    }
  private:
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

// Go's time.Time print (Tick at 2026-… +0000 UTC), reused from Time:
std::string fmtNow() {
    auto ns = duration_cast<nanoseconds>(
        system_clock::now().time_since_epoch());
    auto secs = duration_cast<seconds>(ns);
    std::time_t tt = static_cast<std::time_t>(secs.count());
    std::tm tm{};
    gmtime_r(&tt, &tm);
    char buf[64];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    char out[128];
    std::snprintf(out, sizeof out, "%s.%09lld +0000 UTC", buf,
                  static_cast<long long>((ns - secs).count()));
    return out;
}

int main() {
    Channel<std::string> ticks;                 // ticker.C (chan Time)
    Channel<bool> done;                         // done := make(chan bool)
    std::atomic<bool> stopped{false};           // ticker.Stop()'s flag

    // Go:   ticker := time.NewTicker(500 * time.Millisecond) — the
    // ticker goroutine. Note WHAT we must add that Go's runtime does
    // invisibly: sleep_until(t0+500ms) NOT sleep_for — sleep_for drifts
    // by the loop overhead and ticks SLOW DOWN (the RateLimiting topic's
    // no-drift lesson, applied):
    std::thread ticker([&] {
        auto next = steady_clock::now();
        while (!stopped) {
            next += milliseconds(500);
            std::this_thread::sleep_until(next);
            if (!stopped) ticks.try_send(fmtNow());   // ticker.C <- t
        }
    });

    // Go's consumer: for { select { case <-done: return; case t := <-
    // ticker.C: fmt.Println("Tick at", t) } } — the two-queue poll is
    // the same select2 shape as the Select topic (priority: done first,
    // so Stop() wins a same-instant race):
    std::thread consumer([&] {
        for (;;) {
            if (auto d = done.try_receive()) return;        // case <-done
            if (auto t = ticks.try_receive())               // case t := <-
                std::cout << "Tick at " << *t << std::endl; //  ticker.C
            else
                std::this_thread::sleep_for(milliseconds(1));
        }
    });

    std::this_thread::sleep_for(milliseconds(1600));   // Go: time.Sleep
    stopped = true;                                    // ticker.Stop():
    done.try_send(true);                               //  done <- true
    ticker.join();
    consumer.join();
    std::cout << "Ticker stopped" << std::endl;

    // Three production notes this tiny page hides:
    //   1. Go's ticker.Stop() does NOT close ticker.C (and there is no
    //      ticker.Drain() method) — an already-sent tick can remain in
    //      its 1-slot buffer; our deque simply destroys with the scope;
    //   2. Pre-Go 1.23, time.Tick leaked its underlying ticker if
    //      forgotten (Go 1.23+ taught the GC to collect unreferenced
    //      tickers; time.Tick only panics when d <= 0);
    //   3. 3 ticks in 1600ms (at ~500, ~1000, ~1500) — if your port
    //      shows 2 or 4, the drift bug above is why you're reading it.
}
