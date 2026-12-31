// A timer fires once: construct it with a duration, block until the
// deadline passes, and `stop()` answers whether cancellation won the race
// — mirroring Go's `time.NewTimer`, `<-timer.C` and `Stop()`.
// `std::condition_variable::wait_until` is the parking primitive underneath.
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>

using namespace std::chrono;

class Timer {
  public:
    explicit Timer(milliseconds d) : deadline_(steady_clock::now() + d) {
        thread_ = std::thread([this] {
            std::unique_lock<std::mutex> lk(m_);
            // The predicate is not optional: a `wait_until` without one can
            // return from a spurious wakeup, which would read as "fired".
            // The predicate's own result is the outcome — true = stopped
            // early, false = the deadline truly passed.
            fired_ = !cv_.wait_until(lk, deadline_, [this] { return cancel_; });
        });
    }

    // Blocks until the timer fires or is stopped (`<-timer.C`). Unlike Go,
    // where receiving from a stopped timer's channel blocks forever,
    // `wait()` unblocks and returns `false` if `stop()` cancelled first.
    bool wait() {
        joinOnce();
        std::lock_guard<std::mutex> lk(m_);
        return fired_;
    }

    // Cancels the timer if it has not fired yet (`timer.Stop()`).
    // `std::call_once` ensures `wait()` and `stop()` never race two `join()`
    // calls on the same `std::thread`.
    bool stop() {
        std::unique_lock<std::mutex> lk(m_);
        if (fired_ || stopped_) return false;
        stopped_ = true;
        cancel_ = true;
        cv_.notify_all();
        lk.unlock();
        joinOnce();
        return true;
    }

  private:
    std::mutex m_;
    std::condition_variable cv_;
    std::thread thread_;
    std::once_flag joinFlag_;
    steady_clock::time_point deadline_;
    bool fired_ = false;
    bool cancel_ = false;
    bool stopped_ = false;

    void joinOnce() {
        std::call_once(joinFlag_, [this] {
            if (thread_.joinable()) thread_.join();
        });
    }

  public:
    ~Timer() {
        // Unpark whatever is still waiting, then join exactly once.
        std::unique_lock<std::mutex> lk(m_);
        stopped_ = true;
        cancel_ = true;
        cv_.notify_all();
        lk.unlock();
        joinOnce();
    }
};

int main() {
    // Block until the 2s deadline passes.
    Timer timer1(seconds(2));
    timer1.wait();
    std::cout << "Timer 1 fired" << std::endl;

    // `stop()` racing a 100ms deadline. Drop the duration to 0ms to see the
    // timer fire first instead: which line prints is decided by the race
    // between the deadline and the cancel, and the boolean `stop()` returns
    // is the whole story.
    Timer timer2(milliseconds(100));
    bool stop2 = timer2.stop();
    if (stop2) {
        std::cout << "Timer 2 stopped" << std::endl;
    }
    std::this_thread::sleep_for(seconds(1));
}
