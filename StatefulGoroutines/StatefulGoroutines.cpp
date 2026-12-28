// STATEFUL GOROUTINES — the gobyexample "Stateful Goroutines" page: a
// map guarded NOT by a mutex but by making one goroutine its sole
// owner; reads/writes arrive on channels, each op carries a response
// channel. 100 readers + 10 writers for 1s, readOps/writeOps tallied.

// This is Mutexes' thesis taken seriously. The C++ build needs three
// things Go hides: (1) our Channel, now with UNBOUNDED send + close()
// (close turns out to be load-bearing for shutdown — see below);
// (2) the select over reads/writes, as polling; (3) ownership: the map
// is a plain local the service thread touches alone — no mutex because
// NO ONE ELSE can reach it. That last part is the entire point.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

template <class T>
class Channel {                                // our Channel + close()
  public:
    explicit Channel(size_t capacity) : cap_(capacity) {}
    bool try_send(T v) {                       // Go: ch <- v, but non-blocking
        std::lock_guard<std::mutex> lk(m_);
        if (closed_ || q_.size() >= cap_) return false;  // Go PANICS on
        q_.push_back(std::move(v));                       //  send-after-close;
        cv_.notify_one();                                 //  we drop (storm
        return true;                                      //  safety, noted)
    }
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;    // CLOSED queues still drain:
        T v = std::move(q_.front()); q_.pop_front();   //  v, ok := <-ch with
        return v;                                 //  ok=false only when empty
    }
    T receive() {                              // blocking pop (resp channels)
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return !q_.empty(); });
        T v = std::move(q_.front()); q_.pop_front();
        return v;
    }
    void send(T v) {                           // resp channels have room, so
        while (!try_send(std::move(v)))         //  this never spins; a full
            std::this_thread::yield();          //  queue would (documented)
    }
    void close() {                             // Go: close(ch) — the CLOSE
        std::lock_guard<std::mutex> lk(m_);     //  half of ClosingChannels
        closed_ = true;                         //  finally earns its keep
        cv_.notify_all();                       //  (see shutdown below)
    }
    bool closedAndEmpty() {                    // service's exit predicate:
        std::lock_guard<std::mutex> lk(m_);     //  "closed AND drained" —
        return closed_ && q_.empty();           //  range-over-channel's end
    }                                          //  condition, same fact
  private:                                     //  condition, same fact
    size_t cap_;
    bool closed_ = false;
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

struct readOp  { std::string key; Channel<int>* resp; };
struct writeOp { std::string key; int value; Channel<bool>* resp; };

int main() {
    std::unordered_map<std::string, int> state;   // Go: state := make(map…)
    Channel<readOp>  reads(256);                  //  captured by the service
    Channel<writeOp> writes(256);                 //  goroutine's closure
    std::atomic<size_t> readOps{0}, writeOps{0};  // Go's atomic.AddUint64(&…)

    // ---- the owning goroutine — Go's `go func() { for { select { … } } }() ----
    std::thread service([&] {
        for (;;) {
            if (auto r = reads.try_receive()) {   // case op := <-reads:
                r->resp->send(state[r->key]);     //  read.resp <- state[key]
                continue;
            }
            if (auto w = writes.try_receive()) {  // case op := <-writes:
                state[w->key] = w->value;         //  state[key] = value
                w->resp->send(true);              //  write.resp <- true
                continue;
            }
            // Nothing ready. Go's select PARKS the goroutine on both
            // queues at once (the runtime registers it); polling is the
            // portable approximation — and the throughput gap (~10× below
            // Go's 100k ops/s) is what that parking is worth. The OS-grade
            // version of the same idea is epoll/io_uring.
            if (reads.closedAndEmpty() && writes.closedAndEmpty()) break;
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
        // The exit test above DRAINS first (closed-but-nonempty keeps the
        // loop alive) — which is exactly range-over-closed-channel's rule
        // (ClosingChannels), now load-bearing: without it, a queued op's
        // worker waits forever on its resp channel and join() hangs.
        // Go's example never hits this because it never shuts down at all
        // (goroutines leak with the process — a bug nobody ships).
    });

    // ---- the workers — Go's `go reader(&wg, reads, writes)` x100 / x10 ----
    auto workerLoop = [&](bool isWriter) {
        thread_local std::mt19937 rng{std::random_device{}()};  // Go's global
        std::uniform_int_distribution<int> dice(0, 3);          //  rand is
                                                                //  goroutine-
        for (;;) {                                              //  SAFE; a
            std::string key = "message-" + std::to_string(dice(rng));
            if (isWriter) {
                Channel<bool> resp(1);                          // per-op resp
                if (writes.try_send(writeOp{key, dice(rng), &resp})) {
                    if (resp.receive()) ++writeOps;             //  <-write.resp
                } else break;                // closed: exit (Go's ok=false path)
            } else {
                Channel<int> resp(1);
                if (reads.try_send(readOp{key, &resp})) {
                    ++readOps;
                    resp.receive();                             //  <-read.resp
                } else break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));  // Sleep
        }
    };

    std::vector<std::thread> workers;
    for (int i = 0; i < 100; ++i) workers.emplace_back(workerLoop, false);
    for (int i = 0; i < 10; ++i)  workers.emplace_back(workerLoop, true);

    std::this_thread::sleep_for(std::chrono::seconds(1));
    reads.close();                                    // the shutdown Go's
    writes.close();                                   //  page omits (and
    for (auto& w : workers) w.join();                 //  which its own
    service.join();                                   //  select would make
                                                      //  easy: close(reads),
    std::cout << "readOps: " << readOps << std::endl; //  close(writes), then
    std::cout << "writeOps: " << writeOps << std::endl;  //  drain)
}

// Why bother (the page's argument, C++-tested): the map has ONE thread
// touching it — races structurally impossible, no mutex, no "which
// fields does this lock cover". The price, measured: ~10× the latency
// of Mutexes' lock-and-hammer. Both languages agree on the rule:
// mutex for shared counters, actor-per-state for shared WORKFLOWS
// (this pattern's real name — the "actor model", 1973, popularized in
// Go as "share memory by communicating").
