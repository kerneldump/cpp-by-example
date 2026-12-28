// RANGE OVER CHANNELS — the gobyexample "Range Over Channels" page:
// buffered queue of 2, push two, close, `for elem := range queue`.

// Go's `for x := range ch` = "receive until closed and drained" — the
// close-then-drain handshake is how Go signals "no more values" without
// a sentinel. C++'s port is THE while-receive-optional loop; the close
// side needs the receive-after-close to DRAIN the buffer first (get this
// wrong and you lose the queued items — the classic port bug).
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>

template <typename T>
class Channel {
public:
    explicit Channel(size_t capacity = 0) : cap_(capacity ? capacity : 1) {}

    void send(T v) {                              // queue <- "one"
        std::unique_lock<std::mutex> l(m_);
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
    }

    // receive() = Go's `v, ok := <-ch` as optional: nullopt ONLY when
    // closed AND the buffer is drained — the drain-on-close rule that
    // makes for-range terminate correctly after the last item.
    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        if (buf_.empty()) return std::nullopt;    // closed + drained → ok=false
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;                                 // value → ok=true
    }

    void close() {                                // close(queue)
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();                   // wake every ranged reader
        notFull_.notify_all();                    //   ("for range ch ends when
    }                                            //    close closes ch")

private:
    std::deque<T> buf_;
    size_t cap_;
    bool closed_ = false;
    std::mutex m_;
    std::condition_variable notEmpty_, notFull_;
};

int main() {
    Channel<std::string> queue(2);                // make(chan string, 2)

    queue.send("one");                            // queue <- "one"
    queue.send("two");                            // queue <- "two"
    queue.close();                                // close(queue)

    // Go:   for elem := range queue { fmt.Println(elem) }
    // C++:  the canonical drain loop — optional as the ok:
    while (auto elem = queue.receive())
        std::cout << *elem << std::endl;          // one, two

    // The rules both languages enforce (and your port must too):
    // - close a buffer FULL of items still delivers all items first
    //   (Go's range drains; a receive that returns nullopt on closed
    //   WITHOUT checking empty would print nothing — bug #1);
    // - send on closed channel: Go PANICS; we silently drop (real code
    //   should too — a panic-throwing send in a channel lib is a design
    //   choice Go made and you must copy or consciously break);
    // - close of closed: Go panics again; here it's idempotent — copy
    //   Go's panic if you're modeling Go strictly.

    // What Go's for-range on a channel CANNOT do (and loops over
    // receive() can): break out mid-drain while leaking "still queued"
    // items — same in both languages. The "producer stops, consumer
    // stops early, channel GC'd" dance works identically because Go's
    // GC (and C++'s Channel destructor) handles it.
}
