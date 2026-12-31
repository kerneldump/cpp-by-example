// An alternative to protecting shared state with a mutex is confining that
// state to a single owning thread and sending read/write requests over
// channels, each carrying a reply channel.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

// Bounded `Channel` supporting both blocking (`send`/`receive`) and
// non-blocking (`try_send`/`try_receive`) operations plus `close()` for clean
// drain-and-shutdown.
template <class T>
class Channel {
  public:
    explicit Channel(size_t capacity) : cap_(capacity) {}
    bool try_send(T v) {
        std::lock_guard<std::mutex> lk(m_);
        if (closed_ || q_.size() >= cap_) return false;
        q_.push_back(std::move(v));
        cv_.notify_one();
        return true;
    }
    std::optional<T> try_receive() {
        std::lock_guard<std::mutex> lk(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front()); q_.pop_front();
        return v;
    }
    T receive() {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return closed_ || !q_.empty(); });
        if (q_.empty()) return T{};
        T v = std::move(q_.front()); q_.pop_front();
        cv_.notify_all();
        return v;
    }
    void send(T v) {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return closed_ || q_.size() < cap_; });
        if (closed_) return;
        q_.push_back(std::move(v));
        cv_.notify_all();
    }
    void close() {
        std::lock_guard<std::mutex> lk(m_);
        closed_ = true;
        cv_.notify_all();
    }
    bool closedAndEmpty() {
        std::lock_guard<std::mutex> lk(m_);
        return closed_ && q_.empty();
    }

  private:
    size_t cap_;
    bool closed_ = false;
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

struct readOp  { std::string key; Channel<int>* resp; };
struct writeOp { std::string key; int value; Channel<bool>* resp; };

int main() {
    std::unordered_map<std::string, int> state;
    Channel<readOp>  reads(256);
    Channel<writeOp> writes(256);
    std::atomic<size_t> readOps{0}, writeOps{0};

    // Only `service` touches `state`, draining both `reads` and `writes` until
    // both request channels are closed and empty.
    std::thread service([&] {
        for (;;) {
            if (auto r = reads.try_receive()) {
                r->resp->send(state[r->key]);
                continue;
            }
            if (auto w = writes.try_receive()) {
                state[w->key] = w->value;
                w->resp->send(true);
                continue;
            }
            if (reads.closedAndEmpty() && writes.closedAndEmpty()) break;
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    });

    // Launch 100 reader threads and 10 writer threads, each using a
    // `thread_local` PRNG and a stack-allocated response channel per request.
    auto workerLoop = [&](bool isWriter) {
        thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dice(0, 3);
        for (;;) {
            std::string key = "message-" + std::to_string(dice(rng));
            if (isWriter) {
                Channel<bool> resp(1);
                if (writes.try_send(writeOp{key, dice(rng), &resp})) {
                    if (resp.receive()) ++writeOps;
                } else break;
            } else {
                Channel<int> resp(1);
                if (reads.try_send(readOp{key, &resp})) {
                    resp.receive();
                    ++readOps;
                } else break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };

    std::vector<std::thread> workers;
    for (int i = 0; i < 100; ++i) workers.emplace_back(workerLoop, false);
    for (int i = 0; i < 10; ++i)  workers.emplace_back(workerLoop, true);

    // Run for one second, close the request channels, join all threads, and
    // report completed operation counts.
    std::this_thread::sleep_for(std::chrono::seconds(1));
    reads.close();
    writes.close();
    for (auto& w : workers) w.join();
    service.join();

    std::cout << "readOps: " << readOps << std::endl;
    std::cout << "writeOps: " << writeOps << std::endl;
}
