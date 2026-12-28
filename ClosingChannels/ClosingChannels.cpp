// This example shows closing a channel to signal "no more values",
// and draining it in a loop — the gobyexample "Closing Channels" page
// (the `for i := range jobs` half of it).

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>

// Standalone Channel<T>; the optional from receive() is what makes
// Go's `v, ok := <-ch` and range-over-channel expressible.
template <typename T>
class Channel {
public:
    explicit Channel(std::size_t capacity = 1) : capacity_(capacity ? capacity : 1) {}

    void send(T value) {
        std::unique_lock<std::mutex> lk(mutex_);
        notFull_.wait(lk, [&] { return closed_ || queue_.size() < capacity_; });
        if (closed_) return;   // Go panics; we drop (documented difference)
        queue_.push(std::move(value));
        notEmpty_.notify_one();
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> lk(mutex_);
        notEmpty_.wait(lk, [&] { return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;  // THE "ok == false" case
        T value = std::move(queue_.front());
        queue_.pop();
        notFull_.notify_one();
        return value;
    }

    void close() {
        std::lock_guard<std::mutex> lk(mutex_);
        closed_ = true;              // buffered values stay RECEIVABLE —
                                     // close means "no more sends", not
                                     // "throw away what's queued" (same
                                     // rule as Go)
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
    // Go:   jobs := make(chan int, 5);  ... fill ... ; close(jobs)
    Channel<int> jobs(5);
    jobs.send(1);
    jobs.send(2);
    jobs.send(3);
    jobs.close();  // close BEFORE any receive: the values still drain

    // Go:   for j := range jobs { fmt.Println("job", j) }
    // range over a channel ends when it is closed AND drained. Our
    // version: loop on receive(), stop at nullopt. Same exit condition.
    for (std::optional<int> job; (job = jobs.receive()); ) {
        std::cout << "job " << *job << std::endl;
    }
    // prints:  job 1 / job 2 / job 3

    // After the drain, receive() keeps returning nullopt — a closed,
    // empty channel in Go instantly returns the zero value with ok=false;
    // ours says "no value" (nullopt) instead of handing back a zero.
    std::cout << "channel closed and drained" << std::endl;
}
