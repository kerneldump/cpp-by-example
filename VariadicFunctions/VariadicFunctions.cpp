// VARIADIC FUNCTIONS — the gobyexample "Variadic Functions" page:
// sum(nums ...int), called sum(1,2), sum(1,2,3), and spread sum(nums...).

// Three porting routes, each covering a DIFFERENT slice of what
// `...int` means — pick by who fixes the argument count:
#include <cstdio>
#include <functional>
#include <iostream>
#include <numeric>
#include <vector>

// (1) std::initializer_list — the closest to `nums ...int` for FIXED-
//     type variadics. Call sites look right: sum({1, 2})… (braces are
//     the price: C++ has no bare variadic call syntax without templates)
//     Inside, nums IS a range — the for-less fmt.Print(nums) port:
void sumInit(std::initializer_list<int> nums) {
    std::cout << "[";
    bool first = true;
    for (int n : nums) { std::cout << (first ? "" : " ") << n; first = false; }
    std::cout << "] ";
    int total = 0;                               // Go's range loop, verbatim
    for (int n : nums) total += n;
    std::cout << total << std::endl;
}

// (2) TEMPLATE parameter pack — the full-power version: no braces, and
//     mixed types allowed (Go's ...int is one type; C++'s pack is any
//     arity AND, uncontrolled, any types — the type system moves the
//     guard from the signature to the call site):
template <class... Ints>                       // the pack declaration
void sumPack(int first, Ints... rest) {        // int + pack = Go's
    std::vector<int> nums{first, rest...};     //  (no …int equivalent:
    std::cout << "[";                          //   Go's first arg is also
    for (size_t i = 0; i < nums.size(); ++i)   //   in the pack — C++ packs
        std::cout << (i ? " " : "") << nums[i];//   can follow required
    std::cout << "] " << std::accumulate(nums.begin(), nums.end(), 0)
              << std::endl;                    // std::reduce (C++17!) =
}                                              //  the whole loop: see below

// (3) PLAIN vector parameter — the honest answer for most real code:
//     Go's `sum(nums...)` SPREAD has NO C++17 equivalent at all. You
//     pass the container. (The spread operator exists in JS, arrived
//     nowhere in C++; pack expansion works only INSIDE templates:)
void sumVec(const std::vector<int>& nums) {
    std::cout << "[";
    for (size_t i = 0; i < nums.size(); ++i) std::cout << (i ? " " : "") << nums[i];
    std::cout << "] " << std::accumulate(nums.begin(), nums.end(), 0) << std::endl;
}

int main() {
    sumInit({1, 2});                             // sum(1, 2)
    sumInit({1, 2, 3});                          // sum(1, 2, 3)
    std::vector<int> nums = {1, 2, 3, 4};
    sumVec(nums);                                // sum(nums...) — Go's
    //   SPREAD — the one call form with NO port: you cannot "splatter"
    //   a container into a plain function's arguments (the callee would
    //   need to be a template over arity — and then it's route (2)).
    //   std::apply is the partial escape hatch (see below).
    sumPack(1, 2);                               // sum(1, 2) — brace-free
    sumPack(1, 2, 3);                            // sum(1, 2, 3)
    // sumPack(nums...);                         // ← Go's spread — this
    //                                            //   LINE CANNOT EXIST
    //                                            //   (comment = proof)

    // std::apply IS C++'s only real spread — but it spreads a TUPLE
    // into a callable, and vector→tuple needs the arity at COMPILE
    // time (templates can; runtime vectors can't):
    std::cout << std::apply([](auto... ns) {     // the spread that exists:
        return (0 + ... + ns);                   //  FOLD EXPRESSION (C++17):
    }, std::make_tuple(1, 2, 3, 4)) << " (apply+fold)\n";  //  (0 + ... + ns)
    // Go has folds nowhere; accumulate/reduce are the <numeric> route.

    // The std::accumulate line above deserves the footnote it earns:
    // std::reduce (same header, C++17) = accumulate + an execution
    // policy — std::reduce(std::par, …) parallelizes the sum with three
    // characters. Go's variadic sum has no such upgrade path (a Go
    // sum() parallelizes via… goroutines + channels, i.e. rewriting
    // the function; the template route keeps ONE function body).

    // Why the three-way split is the LESSON, not a workaround: Go's
    // ...int is ONE feature (runtime slice under the hood — `nums` IS
    // []int, and sum(nums...) just passes it through). C++ has no
    // hidden slice: each piece of Go's sugar becomes a different
    // decision — braces (init_list), templates (packs), or "just pass
    // the vector" (route 3, what style guides actually mandate because
    // it's the only one that plays with containers already in hand).
}
