// A channel can synchronize two threads: the main thread waits for a
// worker to finish by receiving from a `done` channel.
#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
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

// The completion value is irrelevant — a single receive returning is the
// signal, as with Go's `chan bool` or `chan struct{}`.
void worker(Channel<int>& done) {
    std::cout << "working" << std::endl;
    done.send(1);
}

int main() {
    Channel<int> done;

    // `std::thread` copies its arguments by default, so the channel must be
    // passed with `std::ref` to be shared.
    std::thread t(worker, std::ref(done));

    // Without this receive, `main` would exit while the worker still runs.
    // Go does the same quietly; C++ is louder: destroying a joinable
    // `std::thread` calls `std::terminate`, so the join below is mandatory.
    done.receive();

    t.join();
}
