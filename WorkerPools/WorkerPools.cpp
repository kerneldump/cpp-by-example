// Here we implement a worker pool using threads and bounded channels,
// mirroring Go by Example's "Worker Pools" page: 3 workers pull from a
// `jobs` channel, sleep one second per task, and push results onto `results`.
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono;

// Go's `fmt.Println` formats an entire line into a buffer and writes it in
// one `write(2)` call. C++'s `std::cout << a << b` performs separate stream
// insertions that can interleave across threads, so we guard line output
// with a mutex.
std::mutex ioM_;
void println(const std::string& s) {
    std::lock_guard<std::mutex> lk(ioM_);
    std::cout << s << '\n';
}

// A bounded, closeable MPMC channel built from a mutex and two condition
// variables (`cv_` for receivers, `cvFull_` for senders). Closing wakes
// both waiting receivers and any senders parked on a full queue.
template <class T>
class Channel {
  public:
    explicit Channel(size_t capacity) : cap_(capacity) {}

    void send(T v) {
        std::unique_lock<std::mutex> lk(m_);
        cvFull_.wait(lk, [&] { return closed_ || q_.size() < cap_; });
        if (closed_) return;
        q_.push_back(std::move(v));
        cv_.notify_one();
    }

    std::optional<T> receive() {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return !q_.empty() || closed_; });
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front());
        q_.pop_front();
        cvFull_.notify_one();
        return v;
    }

    void close() {
        std::lock_guard<std::mutex> lk(m_);
        closed_ = true;
        cv_.notify_all();
        cvFull_.notify_all();
    }

  private:
    size_t cap_;
    bool closed_ = false;
    std::deque<T> q_;
    std::mutex m_;
    std::condition_variable cv_, cvFull_;
};

// Each worker receives jobs until the channel is closed and drained
// (`receive()` returns `std::nullopt`), mirroring `for j := range jobs`.
void worker(int id, Channel<int>& jobs, Channel<int>& results) {
    while (auto j = jobs.receive()) {
        std::string tag = "worker " + std::to_string(id);
        println(tag + " started  job " + std::to_string(*j));
        std::this_thread::sleep_for(seconds(1));
        println(tag + " finished job " + std::to_string(*j));
        results.send(*j * 2);
    }
}

int main() {
    constexpr int numJobs = 5;
    Channel<int> jobs(256);
    Channel<int> results(256);

    // Start 3 workers, initially blocked because there are no jobs yet.
    // `std::thread` copies arguments by default, so `std::ref` is required
    // to pass the channels by reference.
    std::vector<std::thread> workers;
    for (int w = 1; w <= 3; ++w)
        workers.emplace_back(worker, w, std::ref(jobs), std::ref(results));

    // Send 5 jobs and close the channel to indicate that's all the work we have.
    for (int j = 1; j <= numJobs; ++j) jobs.send(j);
    jobs.close();

    // Collect all results of the work, then join the worker threads.
    // Five 1-second jobs finish in ~2 seconds because 3 workers run concurrently.
    for (int a = 1; a <= numJobs; ++a)
        results.receive();
    for (auto& w : workers) w.join();
}
