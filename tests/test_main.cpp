// Test runner. Usage:  vault_tests [report.md]
// Prints results to stdout and (optionally) writes a Markdown test report.
#include <chrono>
#include <fstream>
#include <iostream>
#include "TestFramework.h"
#include "../src/game/LevelManager.h"

#ifndef VH_LEVEL_DIR
#define VH_LEVEL_DIR "levels"
#endif

void registerModelTests(vt::Runner& r);
void registerGameTests(vt::Runner& r);

struct Row {
    std::string area, name;
    bool ok = true;
    std::string msg;
    double ms = 0;
};

int main(int argc, char** argv) {
    vt::Runner runner;
    registerModelTests(runner);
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
        auto t0 = std::chrono::steady_clock::now();
        Row row;
        row.area = t.area;
        row.name = t.name;
        try {
            t.fn(ctx);
        } catch (const vt::Failure& f) {
            row.ok = false; row.msg = f.msg;
        } catch (const std::exception& e) {
            row.ok = false; row.msg = std::string("exception: ") + e.what();
        } catch (...) {
            row.ok = false; row.msg = "unknown exception";
        }
        row.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        (row.ok ? passed : failed)++;
        std::cout << (row.ok ? "[PASS] " : "[FAIL] ") << t.area << " :: " << t.name;
        if (!row.ok) std::cout << "\n       " << row.msg;
        std::cout << std::endl;
        rows.push_back(row);
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed, " << ctx.checks << " assertions\n";

    if (argc > 1) {
        std::ofstream o(argv[1]);
        o << "# Vault Heist - Unit Test Report\n\n";
        o << "**Result: " << passed << " passed, " << failed << " failed, " << ctx.checks << " assertions.**\n\n";
        o << "| # | Area | Test case | Result | Time (ms) |\n|---|---|---|---|---|\n";
        int i = 1;
        for (auto& r : rows)
            o << "| " << i++ << " | " << r.area << " | " << r.name << " | " << (r.ok ? "PASS" : "FAIL") << " | "
              << (int)(r.ms * 100) / 100.0 << " |\n";
        if (failed) {
            o << "\n## Failures\n\n";
            for (auto& r : rows) if (!r.ok) o << "- **" << r.name << "**: `" << r.msg << "`\n";
        }
    }
    return failed == 0 ? 0 : 1;
}
