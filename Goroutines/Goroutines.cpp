// Where Go's `go f()` multiplexes lightweight (~2 KB) goroutines onto an M:N
// runtime scheduler, C++'s standard `<thread>` launches 1:1 OS threads (~1–8 MB
// stack each, scheduled by the kernel). For thousands of concurrent tasks, C++
// programs typically use a thread pool rather than one `std::thread` per task.
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

// `std::cout << a << b` performs separate stream insertions that can interleave
// across threads (and race under ThreadSanitizer), unlike Go's line-buffered
// `fmt.Println`. Guarding output with a `std::mutex` keeps each line intact.
std::mutex printMx;

void worker(int id) {
    std::lock_guard<std::mutex> lk(printMx);
    std::cout << "hello from goroutine " << id << std::endl;
}

int main() {
    // Launch 5 concurrent worker threads, analogous to `go worker(i)`.
    std::vector<std::thread> workers;
    for (int i = 1; i <= 5; ++i)
        workers.emplace_back(worker, i);

    // Every joinable `std::thread` must be joined (or detached) before its
    // destructor runs, or C++ calls `std::terminate()`. Joining all workers
    // waits for completion like `sync.WaitGroup.Wait()`.
    for (auto& t : workers) t.join();

    std::cout << "all workers done" << std::endl;
}
