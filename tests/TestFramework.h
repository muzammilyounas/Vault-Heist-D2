#pragma once
// Minimal from-scratch unit test framework (no STL, no global variables).
// Each test is a plain function  void name(vt::Ctx& vt_ctx).  Every test file
// ends with a register function that lists its tests; main() calls them.
#include <sstream>
#include <string>
#include "../src/core/Algo.h"
#include "../src/core/Box.h"

namespace vt {

struct Failure {
    std::string msg;
};


struct Ctx {
    long long checks = 0;                 // assertions executed
    void* shared = nullptr;               // opaque per-run data (owned by main)
};

typedef void (*TestFn)(Ctx&);

struct TestCase {
    std::string area, name;
    TestFn fn = nullptr;
};

struct Runner {
    List<TestCase> tests;
    void add(const char* area, const char* name, TestFn fn) {
        TestCase t;
        t.area = area;
        t.name = name;
        t.fn = fn;
        tests.push_back(t);
    }
};

template <class T>
std::string str(const T& v) {
    std::ostringstream o;
    o << v;
    return o.str();
}
inline std::string str(const List<int>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
}

} // namespace vt

// TEST(area, name, functionName) { ... }  defines one test function
#define TEST(area, name, fn) static void fn(vt::Ctx& vt_ctx)

#define CHECK(cond)                                                                        \
    do {                                                                                   \
        ++vt_ctx.checks;                                                                   \
        if (!(cond)) throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                       "  CHECK(" #cond ") failed"};                       \
    } while (0)

#define CHECK_EQ(a, b)                                                                     \
    do {                                                                                   \
        ++vt_ctx.checks;                                                                   \
        auto _va = (a);                                                                    \
        auto _vb = (b);                                                                    \
        if (!(_va == _vb))                                                                 \
            throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) +     \
                              "  " #a " == " #b "  (" + vt::str(_va) + " vs " + vt::str(_vb) + ")"}; \
    } while (0)

#define CHECK_THROWS(expr)                                                                 \
    do {                                                                                   \
        ++vt_ctx.checks;                                                                   \
        bool _thrown = false;                                                              \
        try { expr; } catch (...) { _thrown = true; }                                      \
        if (!_thrown) throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                        "  expected exception from " #expr};               \
    } while (0)
