// This example shows channels: a typed pipe one goroutine sends
// values into and another receives from — the gobyexample "Channels"
// page.
//
// C++'s standard library has NO channels (Go's biggest head start).
// We build one from the primitives it does give us — mutex +
// condition_variable — and, per this repo's convention, embed it in
// each topic so every directory stays standalone.

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>

// A minimal channel. std::optional<T> from receive() plays the role of
// Go's two-value receive: `v, ok := <-ch` — nullopt means "closed & drained".
template <typename T>
class Channel {
public:
    // capacity 0 would be Go's UNbuffered (synchronous rendezvous);
    // approximated as capacity 1 here — same observable behavior for
    // these examples, but true unbuffered needs extra handshake.
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    void send(T value) {                                // ch <- value
        std::unique_lock<std::mutex> lk(mutex_);
        notFull_.wait(lk, [&] { return closed_ || queue_.size() < capacity_; });
        if (closed_) return;      // Go PANICS sending on a closed channel;
                                  // we drop silently (documented simplification)
        queue_.push(std::move(value));
        notEmpty_.notify_one();   // wake one waiting receiver
    }

    std::optional<T> receive() {                        // v, ok := <-ch
        std::unique_lock<std::mutex> lk(mutex_);
        notEmpty_.wait(lk, [&] { return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;        // closed and drained
        T value = std::move(queue_.front());
        queue_.pop();
        notFull_.notify_one();    // wake one waiting sender
        return value;
    }

    void close() {                                      // close(ch)
        std::lock_guard<std::mutex> lk(mutex_);
        closed_ = true;
        notEmpty_.notify_all();   // unblock every parked receiver
        notFull_.notify_all();
    }

private:
    std::queue<T> queue_;
    std::size_t capacity_;
    bool closed_ = false;
    std::mutex mutex_;
    std::condition_variable notEmpty_, notFull_;
};

int main() {
    // Go:   messages := make(chan int)
    Channel<int> messages;

    // Go:   go func() { messages <- 3 }()
    // The lambda is the goroutine body; it blocks in send() until main receives.
    std::thread sender([&messages] { messages.send(3); });

    // Go:   msg := <-messages     — blocks until the sender delivers.
    auto msg = messages.receive();

    sender.join();
    std::cout << *msg << std::endl;  // 3  (deref: optional is Go's ok + v fused)
}
