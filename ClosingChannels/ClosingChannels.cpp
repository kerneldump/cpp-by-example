// Closing a channel signals that no more values will be sent, letting a
// receiving loop drain the buffered values and then end.
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>

// The same `Channel<T>` as the other channel topics; the `std::optional`
// from `receive()` is what makes Go's `v, ok := <-ch` and range-over-channel
// expressible.
template <typename T>
class Channel {
  public:
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    // Sending on a closed channel drops the value silently; Go panics.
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

    // Close means "no more sends", not "throw away what is queued":
    // buffered values stay receivable until drained, as in Go.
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
    Channel<int> jobs(5);
    jobs.send(1);
    jobs.send(2);
    jobs.send(3);

    // Close before any receive; the queued values still drain.
    jobs.close();

    // A range over a Go channel ends when the channel is closed and drained;
    // looping on `receive()` until it returns `nullopt` has the same exit
    // condition, once for each buffered value.
    for (std::optional<int> job; (job = jobs.receive());) {
        std::cout << "job " << *job << std::endl;
    }

    // After the drain, `receive()` keeps returning `nullopt`: the optional
    // says "no value" instead of handing back a zero value like Go does.
    std::cout << "channel closed and drained" << std::endl;
}
