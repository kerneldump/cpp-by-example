// This example shows channel DIRECTIONS: Go's `chan<- T` (send-only)
// and `<-chan T` (receive-only) parameter types that make "wrong way"
// usage a COMPILE error — the gobyexample "Channel Directions" page.
//
// C++'s stdlib has no channels at all, let alone directional ones, so
// we hand-roll the safety back with two thin view types.

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>

// Standalone Channel<T> (repo convention: no shared headers).
template <typename T>
class Channel {
public:
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    void send(T value) {
        std::unique_lock<std::mutex> lk(mutex_);
        notFull_.wait(lk, [&] { return closed_ || queue_.size() < capacity_; });
        if (closed_) return;
        queue_.push(std::move(value));
        notEmpty_.notify_one();
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> lk(mutex_);
        notEmpty_.wait(lk, [&] { return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;
        T value = std::move(queue_.front());
        queue_.pop();
        notFull_.notify_one();
        return value;
    }

    void close() {
        std::lock_guard<std::mutex> lk(mutex_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

private:
    std::queue<T> queue_;
    std::size_t capacity_;
    bool closed_ = false;
    std::mutex mutex_;
    std::condition_variable notEmpty_, notFull_;
};

// Go:   func ping(pings chan<- string, from string)
// SendOnly exposes ONLY send/close — if ping tried pings.receive(),
// it wouldn't compile, exactly like Go's chan<-.
template <typename T>
struct SendOnly {
    Channel<T>& ch;
    void send(T v) { ch.send(std::move(v)); }
    void close()   { ch.close(); }
};

// Go:   func pong(pings <-chan string, pongs chan<- string)
// RecvOnly exposes ONLY receive — the mirror image (<-chan T).
template <typename T>
struct RecvOnly {
    Channel<T>& ch;
    std::optional<T> receive() { return ch.receive(); }
};

// Concrete (non-template) worker functions, mirroring Go's typed params:
// ping CAN only send, pong CAN only receive — the compiler enforces the
// direction exactly like Go's chan<- / <-chan would.
void ping(SendOnly<std::string> pings, const std::string& from) {
    pings.send(from + " ping");
}

void pong(RecvOnly<std::string> pings, SendOnly<std::string> pongs) {
    // Go:   msg := <-pings;  pongs <- msg + " pong"
    pongs.send(pings.receive().value_or("") + " pong");
}

int main() {
    Channel<std::string> pings(1), pongs(1);

    // Views are explicit at the call site (Go's directions were implicit).
    std::thread t1(ping, SendOnly<std::string>{pings}, std::string("hello"));
    std::thread t2(pong, RecvOnly<std::string>{pings}, SendOnly<std::string>{pongs});

    std::cout << pongs.receive().value() << std::endl;  // "hello ping pong"

    t1.join();
    t2.join();
}
