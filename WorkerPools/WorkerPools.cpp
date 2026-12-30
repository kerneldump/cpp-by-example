// WORKER POOLS — the gobyexample "Worker Pools" page: 3 workers range
// over a jobs channel, sleep a second per job, send j*2 on results;
// main feeds 5 jobs, close(jobs), collects 5 results (~2s total).

// This is the topic the whole concurrency arc has been building to:
// channels + goroutines + close = thread pool, ~40 lines. Production
// C++ still hand-rolls this (std::async can't bound pool size; the
// standard pool proposal is P2300/execution, still landing) — so this
// port is not just Go-translated, it's what C++ codebases actually
// write. The Channel here is our fullest yet: bounded, close, and a
// BLOCKING receive that ends on close (range-over-channel semantics):
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono;

std::mutex ioM_;                                 // SEE THE BUG BELOW:
void println(const std::string& s) {             //  Go's fmt.Println is
    std::lock_guard<std::mutex> lk(ioM_);        //  ATOMIC PER LINE — not
    std::cout << s << '\n';                      //  because fmt holds some
}                                                //  global lock (it does
                                                 //  NOT): fmt formats the
                                                 //  WHOLE line into a
                                                 //  buffer, then lands it
                                                 //  as ONE w.Write = one
                                                 //  write(2) = one kernel
                                                 //  trip, so two lines
                                                 //  cannot interleave.
                                                 //  C++'s cout is thread-
                                                 //  SAFE (no data race) but
                                                 //  NOT atomic — two threads'
                                                 //  << chains interleave:
                                                 //  "worker worker 32
                                                 //   finished job 4 finished job 5"
                                                 //  (yes, this really
                                                 //  printed before the fix)

template <class T>
class Channel {
  public:
    explicit Channel(size_t capacity) : cap_(capacity) {}
    void send(T v) {                             // blocking send (Go's
        std::unique_lock<std::mutex> lk(m_);     //  jobs <- j parks the
        // closed_ in the predicate AND checked after: v1 waited on SIZE
        // only, so close() while a sender was parked on a FULL queue =
        // sender never woke (v1's close only pinged the consumer cv), and
        // send-after-close was silently accepted. Both fixed; the wake
        // duty lives in close() now.
        cvFull_.wait(lk, [&] { return closed_ || q_.size() < cap_; });
        if (closed_) return;                     //  SENDER when full — both
        q_.push_back(std::move(v));              //   condvars in the stdlib
        cv_.notify_one();                        //   version, unlike most
    }                                            //   ports
    std::optional<T> receive() {                 // for j := range jobs —
        std::unique_lock<std::mutex> lk(m_);     //  BLOCKS until a value…
        cv_.wait(lk, [&] { return !q_.empty() || closed_; });
        if (q_.empty()) return std::nullopt;     //  …or close+drained:
        T v = std::move(q_.front()); q_.pop_front();   //  nullopt ENDS the
        cvFull_.notify_one();                    //   range (Go's ok=false)
        return v;
    }
    void close() {                               // close(jobs) — the
        std::lock_guard<std::mutex> lk(m_);      //  "no more jobs, drain
        closed_ = true;                          //   then exit" signal;
        cv_.notify_all();                        //  received by every
        cvFull_.notify_all();                    //  worker's receive() AND
    }                                            //  by senders parked on a
                                                 //  FULL queue — v1 forgot
                                                 //  the second wake and
                                                 //  hung join() forever
  private:
    size_t cap_;
    bool closed_ = false;
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_, cvFull_;        // two condvars: the
};                                               //  producer/consumer
                                                 //  handshake, stdlib-grade

// Go:   func worker(id int, jobs <-chan int, results chan<- int) {
//           for j := range jobs { …; results <- j * 2 } }
void worker(int id, Channel<int>& jobs, Channel<int>& results) {
    while (auto j = jobs.receive()) {            // for j := range jobs —
        println("worker " + std::to_string(id) + " started  job " + std::to_string(*j));
        std::this_thread::sleep_for(seconds(1)); // time.Sleep(time.Second)
        println("worker " + std::to_string(id) + " finished job " + std::to_string(*j));
        results.send(*j * 2);                    // results <- j * 2
    }                                            //  (receive()==nullopt:
}                                                //   closed+drained → exit)

int main() {
    constexpr int numJobs = 5;                   // const numJobs = 5
    Channel<int> jobs(256);                      // make(chan int, numJobs)
    Channel<int> results(256);                   //  (cap ≥ numJobs so the
                                                 //   feeds never park —
                                                 //   Go's buffered chans)

    std::vector<std::thread> workers;            // for w := 1; w <= 3; w++
    for (int w = 1; w <= 3; ++w)                 //  { go worker(…) }
        workers.emplace_back(worker, w, std::ref(jobs), std::ref(results));
                                                 //  std::ref! threads COPY
                                                 //  their arguments by
                                                 //  default — this is the
                                                 //  C++ tax Go never charges: passing
                                                 //  a Channel by value
                                                 //  would COPY it (and our
                                                 //  Channel's mutex makes
                                                 //  that a COMPILE error —
                                                 //  the Mutexes topic's
                                                 //  "can't copy a lock"
                                                 //  safety, still working)

    for (int j = 1; j <= numJobs; ++j) jobs.send(j);   // jobs <- j x5
    jobs.close();                                // close(jobs) — WITHOUT
                                                 //  this the workers spin
                                                 //  in receive() FOREVER
                                                 //  (the Waitgroups "who
                                                 //  joins?" question,
                                                 //  answered by channels:
                                                 //  close joins the range)

    for (int a = 1; a <= numJobs; ++a)           // for a := 1; a <= 5; a++
        results.receive();                       //  <-results
    for (auto& w : workers) w.join();            // (Go needs no join: the
                                                 //  goroutines exit when
                                                 //  main returns; ours
                                                 //  must be collected)

    // Timing, the point of the whole page: 5 jobs x 1s / 3 workers =
    // ~2s, NOT 5s. Count the interleaving above (three "started" before
    // the first "finished") — that's the pool working. What it took:
    // mutex, TWO condvars, a closed flag — the components of every
    // real-world pool (thread pools, actor systems, Kafka consumers…)
    // in 40 lines you now own. Go's version of this file is 25 lines;
    // the missing 15 are the channels' internals, which Go runs for
    // every chan in every program, forever.
}
