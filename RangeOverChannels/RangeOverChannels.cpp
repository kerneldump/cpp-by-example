// Ranging over a Go channel — `for elem := range queue` — receives until
// the channel is closed and drained. The C++ counterpart is a while loop
// over `receive()`: close first, then drain the buffered values before the
// loop ends.
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>

// The same `Channel<T>` as the other channel topics; each topic stays
// self-contained on purpose.
template <typename T>
class Channel {
  public:
    explicit Channel(size_t capacity = 0) : cap_(capacity ? capacity : 1) {}

    // Sending on a closed channel drops the value silently; Go panics.
    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
    }

    // Returns `nullopt` only when the channel is closed and drained — the
    // drain-on-close rule that lets a range loop see every queued item
    // before it ends.
    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }

    // Closing is idempotent here; a second `close` in Go panics.
    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

  private:
    std::deque<T> buf_;
    size_t cap_;
    bool closed_ = false;
    std::mutex m_;
    std::condition_variable notEmpty_, notFull_;
};

int main() {
    Channel<std::string> queue(2);
    queue.send("one");
    queue.send("two");
    queue.close();

    // The canonical drain loop: `receive()` keeps returning buffered values
    // after the close, and ends the loop with `nullopt` once drained. A
    // `receive` that reported "closed" without checking emptiness would
    // print nothing — the classic porting bug.
    while (auto elem = queue.receive())
        std::cout << *elem << std::endl;
}
