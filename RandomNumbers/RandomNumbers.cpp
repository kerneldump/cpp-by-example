// RANDOM NUMBERS — the gobyexample "Random Numbers" page, on the
// math/rand/v2 version: global IntN/Float64, scaled floats, and the
// SEEDED-GENERATOR DEMO (r2 and r3 print the SAME pairs — the page's
// real lesson: same seed, same "random").

// <random> (stdlib, C++11) splits what Go's rand package fuses:
//   ENGINE (bit generator: mt19937, pcg) vs DISTRIBUTION (mapping to
//   ranges). Go's rand.IntN(n) = engine+distribution fused into one
//   call; C++ makes you hold both pieces — and rewards you: seeded
//   reproducibility, swappable distributions, no global state unless
//   you build it.
#include <chrono>
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>

int main() {
    // THE engine: Mersenne Twister, 1993 — still the default everyone
    // picks (Go's v1 used a similar lagged generator; v2 moved to PCG).
    // Seed it from the clock or random_device (hardware/OS entropy):
    std::mt19937 gen(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()));   // rand.Seed now

    // Go:   fmt.Print(rand.IntN(100), ",")   — IntN = uniform in [0, n)
    // C++:  uniform_int_distribution is INCLUSIVE [a, b] — so (0, 99).
    //       (off-by-one is the port bug here: IntN(100) ≠ uniform(0,100)!)
    std::uniform_int_distribution<int> d100(0, 99);
    std::cout << d100(gen) << "," << d100(gen) << std::endl;    // "71,3"

    // Go:   fmt.Println(rand.Float64())     — uniform in [0.0, 1.0)
    std::uniform_real_distribution<double> d1(0.0, 1.0);
    std::cout << d1(gen) << std::endl;                          // 0.8273...

    // Go:   (rand.Float64()*5)+5            — the scale-and-shift idiom
    std::uniform_real_distribution<double> d5plus(5.0, 10.0);   // same, as
    std::cout << d5plus(gen) << "," << d5plus(gen) << std::endl;// dist params

    // THE POINT OF THE PAGE: same seed → same sequence.
    // Go v2: r2 := rand.New(rand.NewPCG(42, 1024)); r3 same seed → same pair.
    std::mt19937 gen2(42), gen3(42);         // identical seeds (NewPCG(42,·))
    std::cout << d100(gen2) << "," << d100(gen2) << std::endl;   // e.g. "51,92" (libc++)
    std::cout << d100(gen3) << "," << d100(gen3) << std::endl;   // same pair ✓
    // (Subtle C++ portability trap: ISO C++ standardizes mt19937's bit
    //  stream — gen2() yields identical uint32s everywhere — bit-for-bit,
    //  NOT uniform_int_distribution's mapping algorithm: libc++ prints
    //  "51,92" while libstdc++ prints "37,79". Within one toolchain the
    //  seeded pairs always match; cross-platform determinism requires
    //  fixing the distribution math too, which Go's math/rand/v2 does.)

    // Thread safety, because Go's global rand IS safe (mutex internally)
    // and C++'s "global mt19937" is NOT — concurrent d100(gen) on a
    // shared engine is a DATA RACE (silent garbage). The Go-global
    // equivalent in C++ needs a mutex around gen, or thread_local:
    thread_local std::mt19937 perThread(                // Go's per-P sources,
        std::random_device{}());                        //   C++'s way out
    (void)perThread;

    // What's NOT in stdlib (Go's rand/v2 has / crypto/rand has):
    //   rand.Shuffle  → std::shuffle (<algorithm>, needs engine) ✓ exists
    //   rand.Perm     → iota+shuffle yourself (no std::perm — trivial)
    //   uuid.NewV4    → no UUID in stdlib; boost::uuid or libuuid
    // rand() / rand() the C global: exists, uniform-ish at best,
    //   never-seeded default (Go's pre-1.20 complaint about rand.Seed
    //   applies to it times ten) — <random> is the answer, full stop.
    std::vector<int> nums{1, 2, 3, 4, 5};
    std::shuffle(nums.begin(), nums.end(), gen);        // rand.Shuffle port
    for (int n : nums) std::cout << n << " ";
    std::cout << " (shuffled)\n";

    // The distributions library is the silent win: normal (bell curve),
    // poisson, exponential — Go keeps these OUTSIDE the stdlib (gonum).
    // C++ <random> ships them all. Sometimes the stdlib gap runs the
    // other direction.
    std::normal_distribution<double> bell(0.0, 1.0);
    std::cout << "normal draw: " << bell(gen) << std::endl;
}
