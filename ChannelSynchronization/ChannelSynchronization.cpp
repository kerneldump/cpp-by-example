// This example uses a channel to synchronize two goroutines: the
// main goroutine waits for a worker to finish by receiving from a
// "done" channel — the gobyexample "Channel Synchronization" page.

#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>

// Standalone Channel<T> (see README.md convention).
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

void worker(Channel<int>& done) {
    std::cout << "working" << std::endl;
    // Go:   done <- 1  — a value sent on a channel as a COMPLETION SIGNAL.
    // (Go often uses chan bool / struct{}; any type works, the value
    // doesn't matter — the receive returning is the point.)
    done.send(1);
}

int main() {
    // Go:   done := make(chan bool)
    Channel<int> done;

    // Go:   go worker(done)
    std::thread t(worker, std::ref(done));  // std::ref is REQUIRED to pass
                                            // a reference into a thread —
                                            // threads copy arguments by
                                            // default (Go never copies like
                                            // this; classic C++ footgun)

    // Go:   <-done  — main blocks here until worker sends.
    // Without this, main exits while the worker still runs — and Go
    // does the SAME, quietly: no "fatal error: all goroutines are
    // asleep - deadlock!" (that message is for goroutines parked on
    // EACH OTHER; a main that simply returns kills everyone and prints
    // nothing extra). C++ is louder: destroying a JOINABLE thread
    // aborts the process (std::terminate) — the runtime refuses to let
    // you leak a thread the way Go lets you leak a goroutine.
    done.receive();

    t.join();  // must join before t goes out of scope (see note above)
}
