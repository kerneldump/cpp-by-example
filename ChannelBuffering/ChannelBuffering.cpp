// Buffered channels queue values up to their capacity: a send returns as
// soon as there is buffer room, without waiting for a receiver.
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <string>

// The same `Channel<T>` as the other channel topics; each topic stays
// self-contained on purpose.
template <typename T>
class Channel {
  public:
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    // Blocks only while the buffer is full: with room left, `send` returns
    // immediately even if no receiver exists.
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
    Channel<std::string> messages(2);

    // Both sends return immediately because the buffer has room. With
    // Go's unbuffered channel — or capacity 1 here — the first send would
    // block and the program would deadlock, since no reader is running.
    messages.send("buffered");
    messages.send("channel");

    // Receives take values out in FIFO order.
    std::cout << *messages.receive() << std::endl;
    std::cout << *messages.receive() << std::endl;
}
