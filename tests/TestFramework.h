#pragma once
// Minimal from-scratch unit test framework (no external dependencies).
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace vt {

struct TestCase {
    std::string area, name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

struct Registrar {
    Registrar(const char* area, const char* name, std::function<void()> fn) {
        registry().push_back({area, name, std::move(fn)});
    }
};

struct Failure {
    std::string msg;
};

inline int& checkCount() {
    static int c = 0;
    return c;
}

template <class T>
std::string str(const T& v) {
    std::ostringstream o;
    o << v;
    return o.str();
}
inline std::string str(const std::vector<int>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
}

} // namespace vt

#define VT_CAT2(a, b) a##b
#define VT_CAT(a, b) VT_CAT2(a, b)
#define TEST(area, name)                                                                   \
    static void VT_CAT(test_fn_, __LINE__)();                                              \
    static vt::Registrar VT_CAT(test_reg_, __LINE__)(area, name, VT_CAT(test_fn_, __LINE__)); \
    static void VT_CAT(test_fn_, __LINE__)()

#define CHECK(cond)                                                                        \
    do {                                                                                   \
        ++vt::checkCount();                                                                \
        if (!(cond)) throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                       "  CHECK(" #cond ") failed"};                       \
    } while (0)

#define CHECK_EQ(a, b)                                                                     \
    do {                                                                                   \
        ++vt::checkCount();                                                                \
        auto _va = (a);                                                                    \
        auto _vb = (b);                                                                    \
        if (!(_va == _vb))                                                                 \
            throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) +     \
                              "  " #a " == " #b "  (" + vt::str(_va) + " vs " + vt::str(_vb) + ")"}; \
    } while (0)

#define CHECK_THROWS(expr)                                                                 \
    do {                                                                                   \
        ++vt::checkCount();                                                                \
        bool _thrown = false;                                                              \
        try { expr; } catch (...) { _thrown = true; }                                      \
        if (!_thrown) throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                        "  expected exception from " #expr};               \
    } while (0)
