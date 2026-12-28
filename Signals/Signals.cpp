// SIGNALS — the gobyexample "Signals" page: signal.NotifyContext(ctx,
// SIGINT, SIGTERM), <-ctx.Done(), print the cause, "exiting".

// The stdlib piece is std::signal / std::raise (<csignal>, C heritage,
// same syscall underneath). The HARD part is the same in both
// languages: a signal handler runs asynchronously, on any thread,
// with almost nothing legal to call inside it. Go solved it with
// signal.Notify (the runtime handler trampolines into a channel for
// you); C++ stdlib has no trampoline — the async-signal-safe set only
// guarantees atomic_flag-style stores, so the canonical wait is
// "handler sets a flag; someone else polls or waits on a cv".
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <iostream>
#include <thread>

namespace {
// What the handler is ALLOWED to touch: an atomic store. (Strictly,
// the standard only blesses volatile sig_atomic_t; std::atomic<bool>
// is lock-free on every real platform, and production C++ uses
// signalfd/self-pipe/eventfd on Linux — the "wake a select()" trick.)
std::atomic<bool> gotSignal{false};
int signalNumber = 0;
// (Go's signal.Notify wakes a channel; the poll loop below plays the
//  role of the channel receive — see the <-ctx.Done() port.)

// Go:   signal.Notify(ch, SIGINT, SIGTERM) registers a handler that
// feeds a channel. Our handler: record + wake the waiter.
extern "C" void handler(int sig) {
    signalNumber = sig;                 // benign race by design (the
    gotSignal.store(true);              //   handler may fire mid-store)
}
}  // namespace

int main(int argc, char** argv) {
    bool selftest = argc > 1 && std::strcmp(argv[1], "--selftest") == 0;

    // Go:   ctx, stop := signal.NotifyContext(bg, SIGINT, SIGTERM)
    //       defer stop()
    // Register both handlers (the C way — one handler per signal):
    std::signal(SIGINT, handler);       // signal.Notify(c, syscall.SIGINT)
    std::signal(SIGTERM, handler);      //                        SIGTERM)

    std::cout << "awaiting signal" << std::endl;

    // selftest: stand in for the user's Ctrl-C (Go's page has you press
    // it; make test can't) — a thread that "delivers" SIGINT after 100ms.
    std::thread killer;
    if (selftest) {
        killer = std::thread([] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            std::raise(SIGINT);         // raise = "deliver to myself";
        });                             // handler runs here, sets the flag
    }

    // Go:   <-ctx.Done()                — park until the signal arrives.
    // C++'s poll loop (a cv wait would need the handler to notify —
    // and condvar notify is NOT async-signal-safe, so poll; 10ms is
    // indistinguishable from instant for a human pressing Ctrl-C):
    while (!gotSignal.load())
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    if (selftest) killer.join();

    // Go:   fmt.Println(); fmt.Println(context.Cause(ctx)) — the CAUSE
    // is the received signal; Go's syscall.Signal formats as its name.
    std::cout << std::endl;
    std::cout << (signalNumber == SIGINT  ? "interrupt"          // Go's
               : signalNumber == SIGTERM ? "terminated"          //  signal
               : "signal " + std::to_string(signalNumber))       //  .String()
              << std::endl;

    std::cout << "exiting" << std::endl;

    // Go:   defer stop() — restores the DEFAULT handlers. Without it
    // the trapped handlers leak; here: std::signal(SIGINT, SIG_DFL).
    std::signal(SIGINT, SIG_DFL);       // stop()
    std::signal(SIGTERM, SIG_DFL);

    // The signal-trapping rules both languages enforce:
    //   - SIGKILL/SIGSTOP can't be caught (Go ignores them in Notify;
    //     std::signal on them is UB — same "no" from different sources)
    //   - a second Ctrl-C while trapped: Go's handler still runs (it's
    //     just Go code); C++'s handler must survive re-entry — keep it
    //     to an atomic store, which is exactly why the rule exists
    //   - the DEFAULT for untrapped SIGINT is "exit(2)"-equivalent —
    //     Go and C++ binaries both die on Ctrl-C with NO output; the
    //     whole point of this topic is that graceful shutdown is opt-in
    //     in both, via this same register-then-wait shape.
    return 0;
}
