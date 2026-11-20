#pragma once
#include <cstddef>   // size_t

// ---------------------------------------------------------------------------
// List<T> - our own growable array (written from scratch; the STL is not used).
//
//  * contiguous storage, capacity doubles when full -> push_back is amortised O(1)
//  * operator[] is O(1); insert / erase in the middle are O(n) (elements shift)
//  * begin()/end() are plain pointers so range-for loops work
//  * copying makes a deep copy; moving steals the buffer
// T must be default-constructible and assignable.
// ---------------------------------------------------------------------------
template <class T>
class List {
public:
    List() = default;
    // Brace lists such as {1, 2, 3} or {"LL", "RR"}: each element becomes one
    // constructor argument (variadic template; no std::initializer_list needed).
    // Note: List<int> v(5) therefore makes the list {5}, NOT five zeros -
    // use v.resize(n) / v.assign(n, value) for sized lists.
    template <class... Rest>
    List(const T& first, const Rest&... rest) {
        reserve(1 + sizeof...(rest));
        push_back(first);
        (push_back(T(rest)), ...);
    }
    List(const List& o) {
        reserve(o.size_);
        for (size_t i = 0; i < o.size_; ++i) data_[i] = o.data_[i];
        size_ = o.size_;
    }
    List(List&& o) noexcept : data_(o.data_), size_(o.size_), cap_(o.cap_) {
        o.data_ = nullptr;
        o.size_ = o.cap_ = 0;
    }
    List& operator=(const List& o) {
        if (this != &o) {
            List copy(o);
            swapWith(copy);
        }
        return *this;
    }
    List& operator=(List&& o) noexcept {
        if (this != &o) {
            delete[] data_;
            data_ = o.data_;
            size_ = o.size_;
            cap_ = o.cap_;
            o.data_ = nullptr;
            o.size_ = o.cap_ = 0;
        }
        return *this;
    }
    ~List() { delete[] data_; }

    // ---- access ----------------------------------------------------------
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }
    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }
    T* data() { return data_; }
    const T* data() const { return data_; }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    // ---- modification ----------------------------------------------------
    void push_back(const T& v) {
        if (size_ == cap_) {
            T copy = v;                      // v may live inside our own buffer
            grow(cap_ ? cap_ * 2 : 4);
            data_[size_++] = static_cast<T&&>(copy);
        } else {
            data_[size_++] = v;
        }
    }
    void push_back(T&& v) {
        if (size_ == cap_) {
            T moved = static_cast<T&&>(v);
            grow(cap_ ? cap_ * 2 : 4);
            data_[size_++] = static_cast<T&&>(moved);
        } else {
            data_[size_++] = static_cast<T&&>(v);
        }
    }
    void pop_back() {
        if (size_ == 0) return;
        data_[--size_] = T();                // release resources held by the slot
    }
    void clear() {
        for (size_t i = 0; i < size_; ++i) data_[i] = T();
        size_ = 0;
    }
    void reserve(size_t n) {
        if (n > cap_) grow(n);
    }
    void resize(size_t n) { resize(n, T()); }
    void resize(size_t n, const T& value) {
        if (n > cap_) grow(n > cap_ * 2 ? n : cap_ * 2);
        for (size_t i = size_; i < n; ++i) data_[i] = value;
        for (size_t i = n; i < size_; ++i) data_[i] = T();
        size_ = n;
    }
    void assign(size_t n, const T& value) {
        clear();
        resize(n, value);
    }
    // insert before pos, returns pointer to the new element
    T* insert(T* pos, const T& v) {
        size_t idx = (size_t)(pos - data_);
        T copy = v;
        push_back(T());
        for (size_t i = size_ - 1; i > idx; --i) data_[i] = static_cast<T&&>(data_[i - 1]);
        data_[idx] = static_cast<T&&>(copy);
        return data_ + idx;
    }
    // erase one element / a range, returns pointer to the element after it
    T* erase(T* pos) { return erase(pos, pos + 1); }
    T* erase(T* first, T* last) {
        size_t a = (size_t)(first - data_), b = (size_t)(last - data_);
        if (b <= a) return first;
        size_t gap = b - a;
        for (size_t i = a; i + gap < size_; ++i) data_[i] = static_cast<T&&>(data_[i + gap]);
        for (size_t i = size_ - gap; i < size_; ++i) data_[i] = T();
        size_ -= gap;
        return data_ + a;
    }

    bool operator==(const List& o) const {
        if (size_ != o.size_) return false;
        for (size_t i = 0; i < size_; ++i)
            if (!(data_[i] == o.data_[i])) return false;
        return true;
    }
    bool operator!=(const List& o) const { return !(*this == o); }

private:
    T* data_ = nullptr;
    size_t size_ = 0, cap_ = 0;

    void grow(size_t newCap) {
        T* nd = new T[newCap];
        for (size_t i = 0; i < size_; ++i) nd[i] = static_cast<T&&>(data_[i]);
        delete[] data_;
        data_ = nd;
        cap_ = newCap;
    }
    void swapWith(List& o) {
        T* d = data_; data_ = o.data_; o.data_ = d;
        size_t s = size_; size_ = o.size_; o.size_ = s;
        size_t c = cap_; cap_ = o.cap_; o.cap_ = c;
    }
};

// A simple two-field record (replacement for std::pair).
template <class A, class B>
struct Pair {
    A first;
    B second;
};
