// A ticker fires repeatedly: a ticker thread pushes timestamps onto a
// channel while a consumer polls both the tick queue and a `done` queue —
// the select shape of the Select topic with a second source. Compare with
// Timers: a ticker repeats, a timer fires once, and both stop the same way.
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

// A small bounded channel; the 256-slot capacity means the ticker thread
// never blocks.
template <class T>
class Channel {
  public:
    bool try_send(T v) {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.size() >= 256) return false;
        q_.push_back(std::move(v));
        cv_.notify_one();
        return true;
    }
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front());
        q_.pop_front();
        return v;
    }
  private:
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

// Formats the current time the way Go's `time.Time` prints (`+0000 UTC`).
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
    Channel<std::string> ticks;
    Channel<bool> done;
    std::atomic<bool> stopped{false};

    // The ticker thread. It advances a fixed schedule with `sleep_until`
    // rather than `sleep_for`: the latter drifts by the loop overhead and
    // the ticks would slow down.
    std::thread ticker([&] {
        auto next = steady_clock::now();
        while (!stopped) {
            next += milliseconds(500);
            std::this_thread::sleep_until(next);
            if (!stopped) ticks.try_send(fmtNow());
        }
    });

    // The consumer polls `done` before the tick queue, so a stop wins a
    // same-instant race against a tick.
    std::thread consumer([&] {
        for (;;) {
            if (auto d = done.try_receive())
                return;
            if (auto t = ticks.try_receive())
                std::cout << "Tick at " << *t << std::endl;
            else
                std::this_thread::sleep_for(milliseconds(1));
        }
    });

    // Run for 1600ms — ticks land at ~500, ~1000 and ~1500ms — then set the
    // stop flag and release the consumer through `done`.
    std::this_thread::sleep_for(milliseconds(1600));
    stopped = true;
    done.try_send(true);

    ticker.join();
    consumer.join();
    std::cout << "Ticker stopped" << std::endl;
}
