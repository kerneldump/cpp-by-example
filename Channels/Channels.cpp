// Channels are typed pipes that one thread sends values into and another
// receives from. The C++ standard library has none, so each channel topic
// builds one from `std::mutex` and `std::condition_variable`.
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>

// A minimal bounded channel. `receive()` returns `std::optional<T>`, where
// `nullopt` means the channel is closed and drained — the role of Go's
// two-value receive `v, ok := <-ch`.
template <typename T>
class Channel {
  public:
    // Capacity 0 — Go's unbuffered rendezvous — is approximated as capacity
    // 1; the two behave the same in these examples.
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    // Blocks while the buffer is full. Sending on a closed channel drops the
    // value silently; Go panics.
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

int main() {
    Channel<int> messages;

    // An unbuffered send blocks until a receiver is ready: the sender parks
    // inside `send` until `main` reaches `receive`, which then delivers the
    // value directly.
    std::thread sender([&messages] { messages.send(3); });
    auto msg = messages.receive();

    sender.join();
    std::cout << *msg << std::endl;
}
