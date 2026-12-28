// This example shows buffered channels: with capacity, sends don't
// wait for a receiver until the buffer is full — the gobyexample
// "Channel Buffering" page.

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>

// Standalone Channel<T>, same as cpp/Channels (each topic is
// self-contained by design — see cpp/README.md).
template <typename T>
class Channel {
public:
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    void send(T value) {
        std::unique_lock<std::mutex> lk(mutex_);
        // THE buffered lesson: wait only when the buffer is full —
        // with room left, send returns immediately even if no receiver exists.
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
    // Go:   messages := make(chan string, 2)
    // Buffer capacity is the constructor argument here.
    Channel<std::string> messages(2);

    // These sends return IMMEDIATELY (buffer has room) — with Go's
    // unbuffered channel the first send would block and the program
    // would deadlock with no reader running.
    messages.send("buffered");
    messages.send("channel");

    // Receives pull out in FIFO order, same as Go.
    std::cout << *messages.receive() << std::endl;  // buffered
    std::cout << *messages.receive() << std::endl;  // channel
}
