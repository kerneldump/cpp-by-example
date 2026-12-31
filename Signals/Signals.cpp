// Sometimes we want our C++ programs to handle Unix signals gracefully. Where
// Go's `signal.Notify` forwards OS signals onto a channel automatically, C++
// signal handlers (`<csignal>`) are restricted to async-signal-safe operations
// such as writing a `volatile std::sig_atomic_t` or lock-free `std::atomic`.
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

namespace {
std::atomic<bool> gotSignal{false};
volatile std::sig_atomic_t signalNumber = 0;

extern "C" void handler(int sig) {
    signalNumber = sig;
    gotSignal.store(true);
}
}  // namespace

int main(int argc, char** argv) {
    bool selftest = argc > 1 && std::strcmp(argv[1], "--selftest") == 0;

    static_assert(std::atomic<bool>::is_always_lock_free,
                  "atomic<bool> must be lock-free to be signal-safe");

    // Register `handler` for `SIGINT` and `SIGTERM`.
    std::signal(SIGINT, handler);
    std::signal(SIGTERM, handler);

    std::cout << "awaiting signal" << std::endl;

    // In `--selftest` mode (`make test`), a helper thread delivers `SIGINT`
    // after 100ms; interactive `make run` waits for a real Ctrl-C.
    std::thread killer;
    if (selftest) {
        killer = std::thread([] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            std::raise(SIGINT);
        });
    }

    // Poll the atomic flag (`condition_variable::notify_*` is not signal-safe;
    // production Unix servers often write a byte to a `pipe`/`eventfd`).
    while (!gotSignal.load())
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    if (selftest) killer.join();

    std::cout << std::endl;
    std::cout << (signalNumber == SIGINT  ? "interrupt"
               : signalNumber == SIGTERM ? "terminated"
               : "signal " + std::to_string(signalNumber))
              << std::endl;
    std::cout << "exiting" << std::endl;

    // Restore default signal disposition (`SIG_DFL`), mirroring `defer stop()`.
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
    return 0;
}
