// RANGE OVER ITERATORS — the gobyexample "Range Over Iterators" page:
// a linked List[T] exposing All() iter.Seq[T] (the yield/stop protocol).

// Go's iter.Seq[T] = func(yield func(T) bool) — a PUSH iterator: the
// sequence drives, hands you values, and you return false to stop.
// C++ had the MIRROR IMAGE since 1994: the PULL iterator (you drive with
// ++, the sequence just sits there). This topic ports BOTH shapes —
// because C++17 has no coroutines, the push shape is hand-rolled and the
// pull shape is the stdlib original. (C++20 coroutines + C++23
// std::generator make the push version one-line — the future port.)
#include <cstddef>
#include <iostream>
#include <iterator>
#include <memory>

// Go:   type List[T any] struct { head, tail *element[T] }
//       type element[T] struct { next *element[T]; val T }
template <typename T>
class List {
    struct element {
        std::unique_ptr<element> next;           // Go's *element[T] without
        T val;                                   //   the manual free
        explicit element(T v) : val(std::move(v)) {}
    };
    std::unique_ptr<element> head;
    element* tail = nullptr;                     // raw "view" pointer (non-
                                                 //   owning) — C++'s answer
public:                                          //   to "two owners?"
    // Go:   func (lst *List[T]) Push(v T) { ... }
    void push(T v) {
        auto e = std::make_unique<element>(std::move(v));
        if (tail) {                              // Go: lst.tail.next = &element{v}
            element* raw = e.get();              // take the raw view FIRST,
            tail->next = std::move(e);           // then hand ownership over
            tail = raw;                          // (unique_ptr::get = the
        } else {                                 //   Go pointer you wanted)
            head = std::move(e);
            tail = head.get();
        }
    }

    // Go:   func (lst *List[T]) All() iter.Seq[T] {
    //           return func(yield func(T) bool) {
    //               for e := lst.head; e != nil; e = e.next {
    //                   if !yield(e.val) { return } } } }
    // THE port — signature-for-signature this IS iter.Seq: a callable
    // taking "yield: T -> bool", false = early stop. Push iterators in
    // C++ are exactly this pattern (range-v3 calls it for_each).
    template <typename F>
    void forEach(F yield) const {                 // iter.Seq<T> analogue
        for (const element* e = head.get(); e; e = e->next.get())
            if (!yield(e->val)) return;           //   if !yield(...) return
    }

    // The PULL side — std::iterator since C++98: begin/end, ++, *.
    // for (auto x : list) in Go 1.23 would need iter.Seq; in C++11 it
    // needs begin()/end(), which is what this is:
    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const T*;
        using reference         = const T&;

        explicit iterator(const element* p = nullptr) : p_(p) {}
        reference operator*() const { return p_->val; }
        pointer operator->() const { return &p_->val; }
        iterator& operator++() { p_ = p_->next.get(); return *this; }
        iterator operator++(int) { iterator tmp = *this; ++(*this); return tmp; }
        bool operator==(const iterator& o) const { return p_ == o.p_; }
        bool operator!=(const iterator& o) const { return p_ != o.p_; }
    private:
        const element* p_ = nullptr;
    };
    iterator begin() const { return iterator(head.get()); }
    iterator end()   const { return iterator(nullptr); }
};

int main() {
    List<int> lst;                                 // var lst List[int]
    for (int v : {1, 2, 3}) lst.push(v);           // lst.Push(1) x3

    // Go:   for v := range lst.All() { sum += v }   (via the seq)
    int sum = 0;
    lst.forEach([&sum](int v) { sum += v; return true; });   // yield protocol:
    std::cout << "sum: " << sum << std::endl;                // true = keep going
                                                             // (Go's yield too)
    // Go:   for v := range lst.All() { if v == 2 { break } } — EARLY STOP:
    int first2 = 0;
    lst.forEach([&first2](int v) {
        if (v == 2) { first2 = v; return false; }  // break == return false
        return true;
    });
    std::cout << "found: " << first2 << std::endl;

    // And now that begin/end exist, the PULL version — for-range on a
    // custom C++ type, the original 1994 "iterator protocol":
    int sum2 = 0;
    for (int v : lst) sum2 += v;                   // for v := range lst (C++)
    std::cout << "sum (pull): " << sum2 << std::endl;

    // Why two protocols? Pull iterators let the CONSUMER pause ("take
    // my next value when I'm ready"); push iterators let the PRODUCER
    // control layout (trees, generators, async streams). Go picked push
    // (iter.Seq) in 1.23 because generators can't be pull iterators
    // without coroutines. C++'s ranges library (C++20) has both:
    // views (pull) AND the std::generator (C++23, push == iter.Seq).
    // The convergence is total — Go's All() body IS a generator body.
}
