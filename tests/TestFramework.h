#pragma once
// Minimal from-scratch unit test framework (no STL, no global variables).
// Each test is a plain function  void name(vt::Ctx& vt_ctx).  Every test file ends with a register function that lists its
// tests (area, name, a short description of the INPUT); main() runs them.  CHECK_EQ(actual, expected) records both values so the
// generated test report can show input, expected output and actual output for every test case.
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
    std::string expected, actual;         // values of the CHECK_EQ calls of the running test (for the report)
    void note(const std::string& e, const std::string& a) {
        if (expected.size() < 70) { expected += (expected.empty() ? "" : "; ") + e; actual += (actual.empty() ? "" : "; ") + a; }
    }
};

typedef void (*TestFn)(Ctx&);

struct TestCase {
    std::string area, name, input;
    TestFn fn = nullptr;
};

struct Runner {
    List<TestCase> tests;
    void add(const char* area, const char* name, const char* input, TestFn fn) {
        TestCase t;
        t.area = area;
        t.name = name;
        t.input = input;
        t.fn = fn;
        tests.push_back(t);
    }
};

inline std::string str(long long v) { return std::to_string(v); }
inline std::string str(int v) { return std::to_string(v); }
inline std::string str(size_t v) { return std::to_string(v); }
inline std::string str(bool v) { return v ? "true" : "false"; }
inline std::string str(const std::string& v) { return v; }
inline std::string str(const char* v) { return std::string(v); }
inline std::string str(const List<int>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
}

} // namespace vt

#define TEST(fn) static void fn(vt::Ctx& vt_ctx)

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
        vt_ctx.note(vt::str(_vb), vt::str(_va));                                           \
        if (!(_va == _vb))                                                                 \
            throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) +     \
                              "  " #a " == " #b "  (" + vt::str(_va) + " vs " + vt::str(_vb) + ")"}; \
    } while (0)

// CHECK_VALID(call) : a Validator-style call `bool f(..., std::string& why)` must return true
#define CHECK_OK(call)                                                                     \
    do {                                                                                   \
        ++vt_ctx.checks;                                                                   \
        std::string why;                                                                   \
        if (!(call)) throw vt::Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                                       "  validation failed: " + why};                      \
    } while (0)
