// C++ `<random>` separates bit engines (such as `std::mt19937`) from
// distributions (`uniform_int_distribution`, `normal_distribution`), whereas
// Go's `math/rand/v2` fuses both behind methods like `rand.IntN`.
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

int main() {
    std::mt19937 gen(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()));

    // `uniform_int_distribution(a, b)` is inclusive `[a, b]`, so `(0, 99)`
    // matches Go's half-open `rand.IntN(100)`.
    std::uniform_int_distribution<int> d100(0, 99);
    std::cout << d100(gen) << "," << d100(gen) << std::endl;

    // `uniform_real_distribution` draws floats in `[a, b)`, covering both
    // `rand.Float64()` and shifted ranges like `(rand.Float64()*5)+5`.
    std::uniform_real_distribution<double> d1(0.0, 1.0);
    std::cout << d1(gen) << std::endl;

    std::uniform_real_distribution<double> d5plus(5.0, 10.0);
    std::cout << d5plus(gen) << "," << d5plus(gen) << std::endl;

    // Seeding two `mt19937` engines with the same value reproduces identical
    // draws within a toolchain (note that ISO C++ standardizes `mt19937` output
    // bit-for-bit, while distribution mapping algorithms vary across stdlibs).
    std::mt19937 gen2(42), gen3(42);
    std::cout << d100(gen2) << "," << d100(gen2) << std::endl;
    std::cout << d100(gen3) << "," << d100(gen3) << std::endl;

    // Unlike Go's goroutine-safe top-level `rand`, a `std::mt19937` instance is
    // not thread-safe; concurrent code typically uses one `thread_local` engine.
    thread_local std::mt19937 perThread(std::random_device{}());
    (void)perThread;

    // `<algorithm>` provides `std::shuffle` (`rand.Shuffle`), and `<random>`
    // includes statistical distributions like `std::normal_distribution`.
    std::vector<int> nums{1, 2, 3, 4, 5};
    std::shuffle(nums.begin(), nums.end(), gen);
    for (int n : nums) std::cout << n << " ";
    std::cout << " (shuffled)\n";

    std::normal_distribution<double> bell(0.0, 1.0);
    std::cout << "normal draw: " << bell(gen) << std::endl;
}
