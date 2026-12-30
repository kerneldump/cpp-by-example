// TIMERS — the gobyexample "Timers" page: time.NewTimer(2s), <-timer1.C
// (block until fires), timer2 in a goroutine + Stop() returns whether
// it cancelled in time.

// stdlib's honest answer: this is one of the rare places C++ has the
// BETTER primitive — condition_variable::wait_for IS time.After. But
// the full port (two timers, a stop that races the fire) needs the
// Timer class below: mutex+cv+thread, and stop() must answer "did I
// win the race?" exactly like Go's bool. Compare with Tickers (repeat)
// — timer = one shot.
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>

using namespace std::chrono;

class Timer {                                   // time.NewTimer(d) port
  public:
    explicit Timer(milliseconds d) : deadline_(steady_clock::now() + d) {
        thread_ = std::thread([this] {
            std::unique_lock<std::mutex> lk(m_);
            // wait_until = <-timer.C: park until deadline OR stop().
            // Go's runtime parks the GOROUTINE; cv parks the THREAD —
            // same parking, 1000× the stack cost (the Timers-vs-goroutines
            // tax from Goroutines, still due).
            // THE PREDICATE IS NOT OPTIONAL: wait_until WITHOUT one can
            // return no_timeout from a SPURIOUS wakeup, which read as
            // "fired" and ended the wait early — the classic cv bug.
            // With a predicate the wait only ends when cancel_ is set
            // or the deadline truly passes; the return value IS the
            // predicate: true = stopped early, false = reached deadline.
            fired_ = !cv_.wait_until(lk, deadline_, [this] { return cancel_; });
        });
    }
    bool wait() {                                // <-timer.C
        joinOnce();                              //  (join = receive: both
        std::lock_guard<std::mutex> lk(m_);      //   "block until the event")
        return fired_;                           // DIVERGENCE from Go: a
    }                                            //  receive on a STOPPED
                                                 //  timer's t.C blocks
                                                 //  FOREVER in Go; join
                                                 //  can't, so wait()
                                                 //  ANSWERS instead
    bool stop() {                                // stop2 := timer2.Stop()
        std::unique_lock<std::mutex> lk(m_);
        if (fired_ || stopped_) return false;    // LOST the race (or a
        stopped_ = true;                         //  second Stop: Go too
        cancel_ = true;                          //  returns false)
        cv_.notify_all();
        lk.unlock();
        joinOnce();                              // join UNDER CALL_ONCE:
        return true;                             //  wait() and stop() may
    }                                            //  join the same thread_;
  private:                                       //  two joins racing on
    std::mutex m_;                               //  one std::thread is UB
    std::condition_variable cv_;
    std::thread thread_;
    std::once_flag joinFlag_;
    steady_clock::time_point deadline_;
    bool fired_ = false;
    bool cancel_ = false;                        // READ by the predicate
    bool stopped_ = false;                       //  (was WRITE-only dead
    void joinOnce() {                            //   weight before)
        std::call_once(joinFlag_, [this] { if (thread_.joinable()) thread_.join(); });
    }
  public:
    ~Timer() {
        std::unique_lock<std::mutex> lk(m_);     // unpark whatever is
        stopped_ = true; cancel_ = true;         //  still waiting, then
        cv_.notify_all();                        //  join exactly once
        lk.unlock();
        joinOnce();
    }
};

int main() {
    // Go:   timer1 := time.NewTimer(2 * time.Second); <-timer1.C
    Timer timer1(seconds(2));
    timer1.wait();
    std::cout << "Timer 1 fired" << std::endl;

    // Go:   timer2 := time.NewTimer(time.Second)
    //       go func() { <-timer2.C; fmt.Println("Timer 2 fired") }()
    //       stop2 := timer2.Stop()
    Timer timer2(milliseconds(100));             // Go used 1s; 100ms makes
    bool stop2 = timer2.stop();                   //  the RACE tight enough
    if (stop2) {                                  //  to be worth teaching:
        std::cout << "Timer 2 stopped" << std::endl;   // the usual outcome
    }                                             //  (Stop is called ns after
    std::this_thread::sleep_for(seconds(1));      //   NewTimer — we win)
    // In Go, `<-timer2.C` in the goroutine + immediate Stop() has a
    // documented race: if the timer fires FIRST, stop2 == false and
    // "Timer 2 fired" prints. Same here — flip the 100ms to 0ms and run
    // it: the boolean stop() returns is the whole story. That is what
    // Go's timers taught a generation of Go devs about races, and the
    // C++ port teaches it one layer lower: who flips fired_ vs who reads
    // it, and the mutex that makes the answer single-valued.
}
