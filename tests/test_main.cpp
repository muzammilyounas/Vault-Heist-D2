// Test runner. Usage:  vault_tests [report.md]
// Prints results to stdout and (optionally) writes a Markdown test report with input, expected and actual output per test.
#include <ctime>
#include <fstream>
#include <iostream>
#include "TestFramework.h"
#include "../src/game/LevelManager.h"

#ifndef VH_LEVEL_DIR
#define VH_LEVEL_DIR "levels"
#endif

void registerAlgorithmTests(vt::Runner& r);
void registerGameTests(vt::Runner& r);

struct Row {
    std::string area, name, input, expected, actual;
    bool ok = true;
    std::string msg;
    double ms = 0;
};

static std::string cell(const std::string& s) {                    // keep Markdown table cells on one line
    std::string o;
    for (char c : s) o += (c == '|' || c == '\n') ? '/' : c;
    return o.size() > 90 ? o.substr(0, 87) + "..." : o;
}

int main(int argc, char** argv) {
    vt::Runner runner;
    registerAlgorithmTests(runner);
    registerGameTests(runner);
    LevelManager levels;                  // shared by the game tests via ctx.shared
    std::string err;
    if (!levels.loadFolder(VH_LEVEL_DIR, err)) {
        std::cout << "cannot load levels from " << VH_LEVEL_DIR << ": " << err << "\n";
        return 1;
    }
    vt::Ctx ctx;
    ctx.shared = &levels;

    int passed = 0, failed = 0;
    List<Row> rows;
    for (auto& t : runner.tests) {
        clock_t t0 = clock();
        Row row;
        row.area = t.area;
        row.name = t.name;
        row.input = t.input;
        ctx.expected.clear();
        ctx.actual.clear();
        try {
            t.fn(ctx);
        } catch (const vt::Failure& f) {
            row.ok = false; row.msg = f.msg;
        } catch (const std::exception& e) {
            row.ok = false; row.msg = std::string("exception: ") + e.what();
        } catch (...) {
            row.ok = false; row.msg = "unknown exception";
        }
        row.expected = ctx.expected;
        row.actual = ctx.actual;
        row.ms = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        (row.ok ? passed : failed)++;
        std::cout << (row.ok ? "[PASS] " : "[FAIL] ") << t.area << " :: " << t.name;
        if (!row.ok) std::cout << "\n       " << row.msg;
        std::cout << std::endl;
        rows.push_back(row);
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed, " << ctx.checks << " assertions\n";

    if (argc > 1) {
        std::ofstream o(argv[1]);
        o << "# Vault Heist: The Escape Network - Test Report\n\n";
        o << "**Result: " << passed << " passed, " << failed << " failed, " << ctx.checks << " assertions.**\n\n";
        o << "Every test runs headless (no GUI). \"Expected\" / \"Actual\" list the values of the equality checks of the test; tests that\n"
             "validate with the independent Validator (invariants such as V-1 edges, topological order, flow conservation) pass only if the\n"
             "Validator accepts the result.\n\n";
        o << "| # | Area | Test case | Input | Expected | Actual | Result |\n|---|---|---|---|---|---|---|\n";
        int i = 1;
        for (auto& r : rows)
            o << "| " << i++ << " | " << r.area << " | " << r.name << " | " << cell(r.input) << " | " << cell(r.expected.empty() ? "validator accepts" : r.expected)
              << " | " << cell(r.actual.empty() ? (r.ok ? "accepted" : "rejected") : r.actual) << " | " << (r.ok ? "PASS" : "FAIL") << " |\n";
        if (failed) {
            o << "\n## Failures\n\n";
            for (auto& r : rows) if (!r.ok) o << "- **" << r.name << "**: `" << r.msg << "`\n";
        }
    }
    return failed == 0 ? 0 : 1;
}
