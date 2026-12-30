// GOROUTINES — the gobyexample "Goroutines" page (go worker(id) + wait).

// THE most important culture shock in this whole port. Go's `go f()`:
//   - starts a GOROUTINE: ~2KB stack, grows on demand, cost ~100ns
//   - multiplexed by the Go RUNTIME onto OS threads (M:N scheduling)
//   - blocking a goroutine (channel, sleep) parks it; the thread runs
//     the next goroutine. A million concurrent goroutines is normal.
//
// C++ stdlib's answer: std::thread — a raw 1:1 OS thread. ~1-8MB
// stack, ~10µs to start, the OS scheduler does the multiplexing, and
// NOTHING pauses one thread to run another cooperatively. Ten thousand
// std::threads is a red alert; ten thousand goroutines is a Tuesday.
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

std::mutex printMx;                       // why? see worker() below

void worker(int id) {
    // cout << a << b << c is a SEQUENCE of separate insertions, and
    // NOTHING makes it atomic per line: two workers interleaving was
    // OBSERVED here as "hello from goroutine hello from goroutine 1".
    // Go's fmt.Println formats into a pooled buffer and lands it as
    // ONE write(2), which is why its lines never tear — C++ buys the
    // same guarantee with a mutex (WorkerPools has the identical fix).
    // Unlocked concurrent cout is ALSO a ThreadSanitizer race.
    std::lock_guard<std::mutex> lk(printMx);
    std::cout << "hello from goroutine " << id << std::endl;
    // Go's example sleeps briefly so the main goroutine doesn't exit
    // first; here that's handled properly with join() — see below.
}

int main() {
    // Go:   for i := 1; i <= 5; i++ { go worker(i) }
    //       wg.Add(5); ... wg.Wait()
    // C++:  collect the threads, join them all. std::thread IS the
    // WaitGroup-lite: the destructor of a joinable thread CALLS
    // std::terminate — you literally cannot forget to join safely
    // (the "errors are values" philosophy in reverse: forgetting is
    // FATAL here, while Go fails softer than folklore says — a
    // forgotten wg.Wait() does NOT deadlock, main just returns and
    // kills every unfinished goroutine mid-print, silently; it's a
    // forgotten wg.Done() that hangs wg.Wait() forever).
    std::vector<std::thread> workers;
    for (int i = 1; i <= 5; ++i)
        workers.emplace_back(worker, i);   // go worker(i)

    // Go's wg.Wait() == join every thread: main BLOCKS until each has
    // returned. join() also establishes happens-before: everything the
    // worker printed is visible after it (Go's memory model same).
    for (auto& t : workers) t.join();

    std::cout << "all workers done" << std::endl;

    // Output ORDER varies run to run (both languages: true concurrency,
    // no schedule guarantees) — unlike the Go book's printed output,
    // which just happened to come out ordered that day.
    //
    // What you'd ACTUALLY use instead of raw threads in C++: a thread
    // POOL (fixed workers + a task queue — channels topic has the
    // queue; one std::thread per task doesn't scale like `go` does),
    // or std::execution SENDERS/RECEIVERS (P2300, the big executor
    // rewrite, C++26 — landing now; the <execution> that already ships
    // in C++17 headers is only parallel algorithm policies,
    // std::execution::par, a different animal).
    // "goroutine" has no C++ translation; "worker thread on a pooled
    // executor" is the honest phrase.
}
