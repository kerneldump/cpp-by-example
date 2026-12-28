// NON-BLOCKING CHANNEL OPERATIONS — the gobyexample "Non-Blocking
// Channel Operations" page: select with `default` for send/recv/multi.

// Go's select picks whichever case is READY, falling to `default` if
// none is. C++ has no select. The pieces you assemble:
//   - timed/try wait on a condition_variable → "would this block?"
//   - try_send / try_receive on a Channel    → one select case
//   - several channels                        → try each in turn
// This topic also finally implements TRUE RENDEZVOUS for cap 0 (the
// other channel topics approximated; here the approximation would
// print the wrong answer, which is the lesson).
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>

template <typename T>
class Channel {
public:
    explicit Channel(size_t capacity = 0) : cap_(capacity) {}

    // Blocking send — for cap 0 this WAITS for a receiver to be present
    // (true unbuffered rendezvous, Go's semantics).
    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        if (cap_ == 0) {
            // No buffer slot exists; a receiver must be waiting (or
            // arriving). waitingRcv_ is Go's "a parked receive".
            notFull_.wait(l, [&] { return closed_ || waitingRcv_ > 0; });
        } else {
            notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        }
        if (closed_) return;                    // send on closed: Go panics;
        buf_.push_back(std::move(v));           // we drop (safer demo)
        notEmpty_.notify_one();
    }

    // try_send — `select { case ch <- v: ...; default: ... }` for one
    // channel. Returns false if the send WOULD block (Go's default path).
    bool try_send(T v) {
        std::lock_guard<std::mutex> l(m_);
        if (closed_) return false;
        bool wouldBlock = (cap_ == 0) ? (waitingRcv_ == 0)        // no parked receiver
                                      : (buf_.size() >= cap_);    // buffer full
        if (wouldBlock) return false;           // → Go's default branch
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
        return true;
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        waitingRcv_++;                          // "I am parked" — rendezvous
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        waitingRcv_--;
        notFull_.notify_one();
        if (buf_.empty()) return std::nullopt;  // closed & drained (or closed)
        T v = std::move(buf_.front());
        buf_.pop_front();
        return v;
    }

    // try_receive — `select { case v := <-ch: ...; default: ... }`.
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> l(m_);
        if (buf_.empty()) return std::nullopt;  // would block → default
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();                  // a waiting sender can go
        return v;
    }

    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();                  // unblock senders (Go's close
    }                                          //   wakes select's recv cases)

private:
    std::deque<T> buf_;
    size_t cap_;
    bool closed_ = false;
    int waitingRcv_ = 0;                        // parked receivers — this is
    std::mutex m_;                              //   what makes rendezvous
    std::condition_variable notEmpty_, notFull_;//   "ready" (try_send true)
};

int main() {
    Channel<std::string> messages(0);           // make(chan string)
    Channel<bool> signals(0);                   // make(chan bool)

    // Go:   select { case msg := <-messages: ...; default: "no message received" }
    if (auto msg = messages.try_receive())
        std::cout << "received message " << *msg << std::endl;
    else
        std::cout << "no message received" << std::endl;      // ← taken

    // Go:   select { case messages <- msg: ...; default: "no message sent" }
    // Unbuffered with no parked receiver: the send WOULD block → default.
    // (A cap-1 shortcut would wrongly print "sent message" — rendezvous
    //  is not an optimization detail here, it's the semantics.)
    std::string hi = "hi";
    if (messages.try_send(hi))
        std::cout << "sent message " << hi << std::endl;
    else
        std::cout << "no message sent" << std::endl;           // ← taken

    // Go:   select { case msg := <-messages: ...; case sig := <-signals: ...;
    //                default: "no activity" }
    // Multi-channel select = try each receive in priority order (Go
    // randomizes among ready cases; we go first-listed).
    if (auto msg = messages.try_receive()) {
        std::cout << "received message " << *msg << std::endl;
    } else if (auto sig = signals.try_receive()) {
        std::cout << "received signal " << std::boolalpha << *sig << std::endl;
    } else {
        std::cout << "no activity" << std::endl;               // ← taken
    }

    // Go's REAL select superpower this page doesn't show: select with
    // time.After (timeout) and multiple channel cases in a loop —
    // C++'s equivalents are wait_for(pred, duration) (timed) and trying
    // each channel in turn. Fairness (Go randomizes case order to avoid
    // starvation) is your problem in C++, which is to say: it's a
    // scheduling FEATURE Go gives you free.
}
