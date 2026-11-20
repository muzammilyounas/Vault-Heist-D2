#pragma once
// ---------------------------------------------------------------------------
// Box<T> - our own single-owner pointer (replacement for std::unique_ptr).
// The Box deletes the object it owns when it is destroyed or reassigned.
// It can be moved (ownership transfer) but not copied.
// ---------------------------------------------------------------------------

// cast an lvalue to an rvalue so it can be moved (what std::move does)
template <class T>
T&& mv(T& x) { return static_cast<T&&>(x); }

template <class T>
class Box {
public:
    Box() = default;
    Box(decltype(nullptr)) {}
    explicit Box(T* p) : p_(p) {}
    Box(Box&& o) noexcept : p_(o.release()) {}
    template <class U>
    Box(Box<U>&& o) noexcept : p_(o.release()) {}          // Box<Derived> -> Box<Base>
    Box(const Box&) = delete;
    Box& operator=(const Box&) = delete;
    Box& operator=(Box&& o) noexcept {
        if (this != &o) reset(o.release());
        return *this;
    }
    template <class U>
    Box& operator=(Box<U>&& o) noexcept {
        reset(o.release());
        return *this;
    }
    Box& operator=(decltype(nullptr)) {
        reset();
        return *this;
    }
    ~Box() { delete p_; }

    T* get() const { return p_; }
    T* operator->() const { return p_; }
    T& operator*() const { return *p_; }
    explicit operator bool() const { return p_ != nullptr; }
    bool operator==(decltype(nullptr)) const { return p_ == nullptr; }
    bool operator!=(decltype(nullptr)) const { return p_ != nullptr; }
    T* release() {
        T* q = p_;
        p_ = nullptr;
        return q;
    }
    void reset(T* q = nullptr) {
        if (q == p_) return;
        delete p_;
        p_ = q;
    }

private:
    T* p_ = nullptr;
};

// makeBox<T>(args...) = Box<T>(new T(args...))
template <class T, class... A>
Box<T> makeBox(A&&... args) {
    return Box<T>(new T(static_cast<A&&>(args)...));
}
