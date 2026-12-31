// Channel directions restrict a channel parameter to one end: Go's
// `chan<- T` is send-only and `<-chan T` is receive-only, making wrong-way
// use a compile error. The C++ standard library has no channels, let alone
// directional ones, so two thin view types restore the same safety.
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>

// The same `Channel<T>` as the other channel topics; each topic stays
// self-contained on purpose.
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

// Exposes only `send` and `close`: calling `receive` through it does not
// compile, as with Go's `chan<- T`.
template <typename T>
struct SendOnly {
    Channel<T>& ch;
    void send(T v) { ch.send(std::move(v)); }
    void close()   { ch.close(); }
};

// Exposes only `receive` — the mirror image of Go's `<-chan T`.
template <typename T>
struct RecvOnly {
    Channel<T>& ch;
    std::optional<T> receive() { return ch.receive(); }
};

// The workers take view types rather than the channel itself, so the
// compiler enforces each direction.
void ping(SendOnly<std::string> pings, const std::string& from) {
    pings.send(from + " ping");
}

void pong(RecvOnly<std::string> pings, SendOnly<std::string> pongs) {
    pongs.send(pings.receive().value_or("") + " pong");
}

int main() {
    Channel<std::string> pings(1), pongs(1);

    // Go's direction conversion is implicit; the views are applied
    // explicitly at the call site.
    std::thread t1(ping, SendOnly<std::string>{pings}, std::string("hello"));
    std::thread t2(pong, RecvOnly<std::string>{pings}, SendOnly<std::string>{pongs});

    std::cout << pongs.receive().value() << std::endl;

    t1.join();
    t2.join();
}
