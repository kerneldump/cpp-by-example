// WAITGROUPS — the gobyexample "WaitGroups" page: sync.WaitGroup, 5
// workers each sleeping a second, wg.Go(func(){worker(i)}), wg.Wait().

// stdlib hole, precisely stated: std::thread joins ONE thread; a
// WaitGroup waits for N ARBITRARY tasks with a counter. The port is
// exactly as long as Go's type (three members) — and the reason it
// doesn't ship in the stdlib is the same reason for half of this repo:
// Go's sync package IS the C++ concurrency stdlib that never arrived
// (the arriving version, std::execution/P2300, is still landing).
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

using namespace std::chrono;

class WaitGroup {                                // sync.WaitGroup, verbatim
  public:
    void add(int n = 1) {                        // wg.Add(1) — Go requires
        std::lock_guard<std::mutex> lk(m_);      //  the call BEFORE the
        counter_ += n;                           //  go; our Go 1.25+ page
    }                                            //  uses wg.Go (Go 1.25's
    void done() {                                //  sugar for the same
        std::lock_guard<std::mutex> lk(m_);      //   ordering — we bake
        if (--counter_ < 0)                      //   Add into go(): the
            std::abort();                        //   ordering bug Go 1.25
        if (counter_ == 0)                       //   was invented to kill
            cv_.notify_all();                    //   is made unpossible
    }                                            //   at the type level
    void wait() {                                // wg.Wait() — BUT waiting
        std::unique_lock<std::mutex> lk(m_);     //  for counter==0 is NOT
        cv_.wait(lk, [&] { return counter_ == 0; });   //  the whole story
        // counter==0 means every task CALLED done() — each thread is by
        // now still RUNNING: unwinding its frame, destroying the captured
        // fn. v1 detached and let main() proceed: exit() then destroyed
        // globals underneath live threads (the teardown race TSan flags;
        // it bites for real the moment fn touches a static). Go cannot
        // have this bug — goroutines aren't OS threads. Ours are, so
        // Wait() finishes the job as the COLLECTIVE JOIN it is claimed
        // to be: hand the threads out, join them OFF-LOCK (done() is
        // already past its lock; join needs none — holding m_ here
        // would deadlock any tail that calls add()/done()).
        std::vector<std::thread> tails;
        tails.swap(threads_);
        lk.unlock();
        for (auto& t : tails) t.join();
    }
    void go(std::function<void()> fn) {          // wg.Go(func(){…}) —
        add();                                   //  the Go 1.25 API this
        std::lock_guard<std::mutex> lk(m_);      //  page demonstrates:
        threads_.emplace_back([this, fn = std::move(fn)] {   //  Add+launch+
            fn();                                //  Done in one call —
            done();                              //  and NO detach(): the
        });                                      //  threads live here until
    }                                            //  wait() joins them.
    ~WaitGroup() {                               // forgotten wait()? Go's
        for (auto& t : threads_) {               //  WaitGroup just leaks
            if (t.joinable()) t.join();          //  goroutines with the
        }                                        //  process; a member
    }                                            //  vector of JOINABLE
  private:                                       //  threads destroys as
    std::mutex m_;                               //  std::terminate — mop
    std::condition_variable cv_;                 //  up instead (a hung
    int counter_ = 0;                            //  fn hangs ~WaitGroup
    std::vector<std::thread> threads_;           //  too: honest trade).
};

// Go:   func worker(id int) { Printf("Worker %d starting\n", id);
//                             Sleep(time.Second); Printf("Worker %d done\n", id) }
void worker(int id) {
    std::printf("Worker %d starting\n", id);
    std::this_thread::sleep_for(seconds(1));
    std::printf("Worker %d done\n", id);
}

int main() {
    WaitGroup wg;                                // var wg sync.WaitGroup
    for (int i = 1; i <= 5; ++i) {
        // Go 1.25's wg.Go(func(){ worker(i) }) — and HERE is the bug
        // the loop teaches: the closure captures i. In Go, loop vars are
        // PER-ITERATION since 1.22 (each closure got its own i). In C++,
        // a [&] capture of i would read i==6 FIVE times (the thread runs
        // after the loop): value-capture [i] is the Go-1.22 behavior,
        // and the reason pre-1.22 Go code wrote `i := i` in loops —
        // Go devs and C++ devs have been fixing the SAME bug from
        // opposite ends for a decade:
        wg.go([i] { worker(i); });               // capture BY VALUE
    }
    wg.wait();                                   // wg.Wait()
    std::cout << "All workers done" << std::endl;

    // What stdlib gives you INSTEAD of a WaitGroup, and when it wins:
    //   vector<thread> + join loop — the idiomatic fixed-N pattern
    //     (equivalent, no counter to keep honest: RAII does it);
    //   std::async + futures — per-task results (wait = get each);
    //   std::jthread (C++20) — AUTO-joins on destruction: the "forgot
    //     to Wait" bug deleted at the type level (jthread is to thread
    //     as wg.Go is to Add+go+Done: both move the bookkeeping into
    //     the type).
    // The WaitGroup SHAPE still wins for one case the list can't do:
    // producers and consumers in DIFFERENT code adding/done-ing the
    // same counter (a job queue with dynamic inflight count) — which
    // is where Go's wg.Add(-delta) exists too, and where this 20-line
    // class earns its keep again.
}
