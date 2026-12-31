// Go 1.23 introduced push-based iterators (`iter.Seq[T]`, a function taking
// `yield func(T) bool`), whereas C++ range-based `for` loops use pull-based
// `begin()` / `end()` iterators (C++23 adds coroutine-based `std::generator`
// for push-style sequences). This `List<T>` implements both styles.
#include <cstddef>
#include <iostream>
#include <iterator>
#include <memory>

template <typename T>
class List {
    struct element {
        std::unique_ptr<element> next;
        T val;
        explicit element(T v) : val(std::move(v)) {}
    };
    std::unique_ptr<element> head;
    element* tail = nullptr;

public:
    // Each node is uniquely owned by its predecessor (`head` owns the first),
    // while `tail` holds a non-owning raw pointer for `O(1)` appends.
    void push(T v) {
        auto e = std::make_unique<element>(std::move(v));
        if (tail) {
            element* raw = e.get();
            tail->next = std::move(e);
            tail = raw;
        } else {
            head = std::move(e);
            tail = head.get();
        }
    }

    // Push iterator (`iter.Seq[T]`): passes each element to `yield` and stops
    // early when `yield` returns `false`.
    template <typename F>
    void forEach(F yield) const {
        for (const element* e = head.get(); e; e = e->next.get())
            if (!yield(e->val)) return;
    }

    // Standard C++ forward iterator enabling `for (const auto& x : lst)`.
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
    List<int> lst;
    for (int v : {1, 2, 3}) lst.push(v);

    // Traverse every element via `forEach` by returning `true` from `yield`.
    int sum = 0;
    lst.forEach([&sum](int v) { sum += v; return true; });
    std::cout << "sum: " << sum << std::endl;

    // Returning `false` stops iteration early, matching `break` in a Go range
    // over `iter.Seq`.
    int first2 = 0;
    lst.forEach([&first2](int v) {
        if (v == 2) { first2 = v; return false; }
        return true;
    });
    std::cout << "found: " << first2 << std::endl;

    // Pull-based range-`for` over `begin()` and `end()`.
    int sum2 = 0;
    for (int v : lst) sum2 += v;
    std::cout << "sum (pull): " << sum2 << std::endl;
}
