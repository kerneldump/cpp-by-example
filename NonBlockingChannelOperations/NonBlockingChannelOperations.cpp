// In Go, a `select` with a `default` branch performs non-blocking sends and
// receives. We expose `try_send` and `try_receive` on `Channel`—including true
// unbuffered (`capacity == 0`) rendezvous semantics so a non-blocking send
// succeeds only when a receiver is already waiting.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

template <typename T>
class Channel {
public:
    explicit Channel(size_t capacity = 0) : cap_(capacity) {}

    // For `cap_ == 0`, pair exclusively with an unclaimed waiting receiver
    // (`parkedRcv_ > claimedRcv_`) and block until that receiver takes the slot.
    void send(T v) {
        std::unique_lock<std::mutex> l(m_);
        if (cap_ == 0) {
            notFull_.wait(l, [&] { return closed_ || parkedRcv_ > claimedRcv_; });
            if (closed_) return;
            ++claimedRcv_;
            auto slot = std::make_shared<Slot>();
            slot->value = std::move(v);
            rendez_.push_back(slot);
            notEmpty_.notify_all();
            taken_.wait(l, [&] { return closed_ || slot->taken; });
            if (!slot->taken) {
                removeSlot(slot);
                --claimedRcv_;
            }
            return;
        }
        notFull_.wait(l, [&] { return closed_ || buf_.size() < cap_; });
        if (closed_) return;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
    }

    // Non-blocking send (`select { case ch <- v: ... default: ... }`): returns
    // `false` immediately if no buffer space or waiting receiver is available.
    bool try_send(T v) {
        std::lock_guard<std::mutex> l(m_);
        if (closed_) return false;
        if (cap_ == 0) {
            if (parkedRcv_ == claimedRcv_) return false;
            ++claimedRcv_;
            auto slot = std::make_shared<Slot>();
            slot->value = std::move(v);
            rendez_.push_back(std::move(slot));
            notEmpty_.notify_all();
            return true;
        }
        if (buf_.size() >= cap_) return false;
        buf_.push_back(std::move(v));
        notEmpty_.notify_one();
        return true;
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> l(m_);
        if (cap_ == 0) {
            ++parkedRcv_;
            notFull_.notify_all();
            notEmpty_.wait(l, [&] { return closed_ || !rendez_.empty(); });
            --parkedRcv_;
            if (rendez_.empty()) return std::nullopt;
            auto slot = rendez_.front();
            rendez_.pop_front();
            --claimedRcv_;
            slot->taken = true;
            taken_.notify_all();
            return std::move(slot->value);
        }
        notEmpty_.wait(l, [&] { return closed_ || !buf_.empty(); });
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }

    // Non-blocking receive (`select { case v := <-ch: ... default: ... }`).
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> l(m_);
        if (cap_ == 0) {
            if (rendez_.empty()) return std::nullopt;
            auto slot = rendez_.front();
            rendez_.pop_front();
            --claimedRcv_;
            slot->taken = true;
            taken_.notify_all();
            return std::move(slot->value);
        }
        if (buf_.empty()) return std::nullopt;
        T v = std::move(buf_.front());
        buf_.pop_front();
        notFull_.notify_one();
        return v;
    }

    void close() {
        std::lock_guard<std::mutex> l(m_);
        closed_ = true;
        notEmpty_.notify_all();
        notFull_.notify_all();
        taken_.notify_all();
    }

private:
    struct Slot { T value; bool taken = false; };
    void removeSlot(const std::shared_ptr<Slot>& s) {
        for (auto it = rendez_.begin(); it != rendez_.end(); ++it)
            if (*it == s) { rendez_.erase(it); return; }
    }

    std::deque<T> buf_;
    std::deque<std::shared_ptr<Slot>> rendez_;
    size_t cap_;
    bool closed_ = false;
    int parkedRcv_ = 0;
    int claimedRcv_ = 0;
    std::mutex m_;
    std::condition_variable notEmpty_, notFull_, taken_;
};

int main(int argc, char** argv) {
    bool selfcheck = argc > 1 && std::string(argv[1]) == "--rendezvous-check";

    Channel<std::string> messages(0);
    Channel<bool> signals(0);

    // Non-blocking receive: when no value is ready, take the `else` (`default`)
    // branch immediately.
    if (auto msg = messages.try_receive())
        std::cout << "received message " << *msg << std::endl;
    else
        std::cout << "no message received" << std::endl;

    // Non-blocking send: because `messages` is unbuffered and has no waiting
    // receiver, `try_send` returns `false`.
    std::string hi = "hi";
    if (messages.try_send(hi))
        std::cout << "sent message " << hi << std::endl;
    else
        std::cout << "no message sent" << std::endl;

    // Multi-way non-blocking select checks each channel in turn before falling
    // back to `no activity`.
    if (auto msg = messages.try_receive()) {
        std::cout << "received message " << *msg << std::endl;
    } else if (auto sig = signals.try_receive()) {
        std::cout << "received signal " << std::boolalpha << *sig << std::endl;
    } else {
        std::cout << "no activity" << std::endl;
    }

    // `--rendezvous-check` (`make test`) verifies blocking unbuffered handoffs,
    // exclusive sender-receiver pairing, and `close()` wakeup across threads.
    if (selfcheck) {
        Channel<int> ch(0);
        std::thread snd([&] { ch.send(7); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        auto got = ch.receive();
        snd.join();
        bool ok1 = got && *got == 7;
        std::cout << (ok1 ? "rendezvous: send-first OK"
                          : "rendezvous: FAIL send-first")
                  << std::endl;

        Channel<int> two(0);
        std::atomic<int> sum{0};
        std::thread r1([&] { sum.fetch_add(*two.receive()); });
        std::thread s1([&] { two.send(10); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::thread s2([&] { two.send(20); });
        std::thread r2([&] { sum.fetch_add(*two.receive()); });
        r1.join(); r2.join(); s1.join(); s2.join();
        bool ok2 = sum.load() == 30;
        std::cout << (ok2 ? "rendezvous: exclusive pairing OK"
                          : "rendezvous: FAIL pairing") << std::endl;

        Channel<int> shut(0);
        std::thread blocked([&] { shut.send(1); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        shut.close();
        blocked.join();
        std::cout << "rendezvous: close unblocks sender OK" << std::endl;
        return (ok1 && ok2) ? 0 : 1;
    }
}
