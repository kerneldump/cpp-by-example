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
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

template <typename T>
class Channel {
public:
    explicit Channel(size_t capacity = 0) : cap_(capacity) {}

    // Blocking send. cap 0 = TRUE rendezvous, Go's hchan semantics:
    // the value is handed to a PARKED receiver and send() does not
    // return until the receiver has TAKEN it. Three bugs lived here:
    //   1. receive() announced itself WITHOUT notifying notFull_, so
    //      send-first and receive-first slept forever (deadlock);
    //   2. the parked receiver was never CONSUMED, so every sender
    //      that saw a parked receiver queued another item into the
    //      "unbuffered" channel;
    //   3. the first fix CLAIMED receivers by decrementing parkedRcv_
    //      itself — but receive() also decremented it on departure,
    //      double-spending one registration, going NEGATIVE, and
    //      poisoning every later predicate. Two counters, each owned
    //      by exactly one side: parkedRcv_ (receiver-owned) and
    //      claimedRcv_ (sender-owned). A sender may hand off only when
    //      parkedRcv_ > claimedRcv_ — an UNCLAIMED parked receiver.
    //      (Go's runtime pairs specific sudogs; notify_all stands in
    //      for that precision — notify_one can wake an UNPAIRED
    //      receiver, the paired one never wakes, value sits forever.)
    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        if (cap_ == 0) {
            notFull_.wait(l, [&] { return closed_ || parkedRcv_ > claimedRcv_; });
            if (closed_) return;                   // Go panics; we drop
            ++claimedRcv_;                         // claim the unclaimed
            auto slot = std::make_shared<Slot>();  //   parked receiver
            slot->value = std::move(v);
            rendez_.push_back(slot);               // COPY: sender keeps a
            notEmpty_.notify_all();                //  handle to read taken
            taken_.wait(l, [&] { return closed_ || slot->taken; });
            if (!slot->taken) {                    // closed mid-handoff:
                removeSlot(slot);                  //  un-claim and leave
                --claimedRcv_;
            }
            return;                                // Go's send returns only
        }                                          //  AFTER the take
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;                       // send on closed: Go
        buf_.push_back(std::move(v));              // panics, we drop
        notEmpty_.notify_one();
    }

    // try_send — `select { case ch <- v: ...; default: ... }` for one
    // channel. Returns false if the send WOULD block (Go's default path).
    bool try_send(T v) {
        std::lock_guard<std::mutex> l(m_);
        if (closed_) return false;
        if (cap_ == 0) {
            if (parkedRcv_ == claimedRcv_) return false;  // no UNCLAIMED
            ++claimedRcv_;                        // parked receiver → default
            auto slot = std::make_shared<Slot>();
            slot->value = std::move(v);
            rendez_.push_back(std::move(slot));
            notEmpty_.notify_all();
            return true;                          // fire-and-forget: the
        }                                         //  select's send case did
        if (buf_.size() >= cap_) return false;    //  NOT wait for the take
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
        return true;
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        if (cap_ == 0) {
            ++parkedRcv_;                         // "I am parked" —
            notFull_.notify_all();                //  wake a parked sender.
            notEmpty_.wait(l, [&] { return closed_ || !rendez_.empty(); });
            --parkedRcv_;                         // no longer parked
            if (rendez_.empty()) return std::nullopt;   // closed & drained
            auto slot = rendez_.front();
            rendez_.pop_front();
            --claimedRcv_;                        // this take fulfills a
            slot->taken = true;                   // sender's claim
            taken_.notify_all();                  // release the sender:
            return std::move(slot->value);        //  Go's send returns
        }                                         //  AFTER the take
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();                    // a buffered-mode sender
        return v;                                 //  can fill its slot now
    }

    // try_receive — `select { case v := <-ch: ...; default: ... }`.
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> l(m_);
        if (cap_ == 0) {
            if (rendez_.empty()) return std::nullopt;   // would block → default
            auto slot = rendez_.front();
            rendez_.pop_front();
            --claimedRcv_;                        // the take fulfills the
            slot->taken = true;                   //   sender's claim
            taken_.notify_all();                  // a blocking sender may
            return std::move(slot->value);        //  return now
        }
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();                    // a waiting sender can go
        return v;
    }

    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();                    // unblock senders (Go's close
        taken_.notify_all();                      //   wakes select's recv
    }                                            //   cases AND handoffs)

private:
    struct Slot { T value; bool taken = false; };
    // The rendezvous deque itself owns the slots until a receive takes
    // one, so no extra keep-alive is needed: deque shared_ptrs release
    // on pop (or at Channel destruction if closed first).
    void removeSlot(const std::shared_ptr<Slot>& s) {
        for (auto it = rendez_.begin(); it != rendez_.end(); ++it)
            if (*it == s) { rendez_.erase(it); return; }
    }

    std::deque<T> buf_;                           // buffered items (cap > 0)
    std::deque<std::shared_ptr<Slot>> rendez_;    // handed-off values awaiting take
    size_t cap_;
    bool closed_ = false;
    int parkedRcv_ = 0;                           // parked receivers —
    int claimedRcv_ = 0;                          //   claimed by a sender
    std::mutex m_;                                //   (parked > claimed =
    std::condition_variable notEmpty_, notFull_,  //     rendezvous READY)
                          taken_;
};

int main(int argc, char** argv) {
    // --rendezvous-check: exercise the BLOCKING send/receive the Go
    // page never reaches (its main() is single-threaded, which is what
    // MASKED the rendezvous deadlock for so long). make test runs it.
    bool selfcheck = argc > 1 && std::string(argv[1]) == "--rendezvous-check";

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

    if (selfcheck) {
        // 1. send-first (the deadlocking case): sender parks, receiver
        //    arrives, value hands off, BOTH move on. With the old code
        //    this hung forever: arrival never notified notFull_.
        Channel<int> ch(0);
        std::thread snd([&] { ch.send(7); });       // parks: no receiver yet
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        auto got = ch.receive();                    // arrives → wakes sender
        snd.join();                                 // sender returns AFTER take
        bool ok1 = got && *got == 7;
        std::cout << (ok1 ? "rendezvous: send-first OK"
                          : "rendezvous: FAIL send-first")
                  << std::endl;
        // 2. one parked receiver, TWO blocking senders: each sender
        //    must claim a DISTINCT receiver — the second one waits for
        //    a second receive() instead of sneak-queueing an item.
        Channel<int> two(0);
        std::atomic<int> sum{0};
        std::thread r1([&] { sum.fetch_add(*two.receive()); });   // parks first
        std::thread s1([&] { two.send(10); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::thread s2([&] { two.send(20); });            // must still wait:
        std::thread r2([&] { sum.fetch_add(*two.receive()); });   //  needs r1's exit
        r1.join(); r2.join(); s1.join(); s2.join();
        bool ok2 = sum.load() == 30;
        std::cout << (ok2 ? "rendezvous: exclusive pairing OK"
                          : "rendezvous: FAIL pairing") << std::endl;
        // 3. close() wakes a parked sender (Go: close panics the sender;
        //    we drop and return — the point is NOTHING sleeps forever).
        Channel<int> shut(0);
        std::thread blocked([&] { shut.send(1); });  // parks: no receiver
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        shut.close();                                 // must wake it
        blocked.join();
        std::cout << "rendezvous: close unblocks sender OK" << std::endl;
        return (ok1 && ok2) ? 0 : 1;
    }
}
