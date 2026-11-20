// Section 10 benchmarks. Runs WITHOUT the GUI and WITHOUT event recording
// (every structure has a nullptr EventLog, so emit() returns immediately).
//
// Usage:  vault_bench [output_folder]
// Writes one CSV per experiment plus benchmark_results.md (Markdown tables).
#include "../src/core/Algo.h"
#include "../src/core/Box.h"
#include <ctime>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include "../src/model/AVLTree.h"
#include "../src/model/BST.h"
#include "../src/model/MaxHeap.h"

// processor time from the C library <ctime> (microsecond resolution on macOS/Linux)
static double msSince(clock_t t0) { return 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC; }

// median of `reps` runs of f (milliseconds)
template <class F>
static double timeIt(int reps, F f) {
    List<double> v;
    for (int i = 0; i < reps; ++i) {
        clock_t t0 = clock();
        f();
        v.push_back(msSince(t0));
    }
    sortAsc(v);
    return v[v.size() / 2];
}

static List<int> sortedKeys(int n) {
    List<int> v;
    v.resize(n);
    for (int i = 0; i < n; ++i) v[i] = i + 1;
    return v;
}
static List<int> randomKeys(int n, unsigned seed) {
    List<int> v = sortedKeys(n);
    Rng rng(seed);
    shuffleList(v, rng);
    return v;
}

struct Table {
    std::string title, note;
    List<std::string> header;
    List<List<std::string>> rows;
};

static std::string fmt(double v, int prec = 2) {
    char b[64];
    snprintf(b, sizeof b, "%.*f", prec, v);
    return b;
}

// ---------------------------------------------------------------------------
// counted sorting algorithms for the comparison experiment (from scratch)
// ---------------------------------------------------------------------------
struct SortStats { long long cmp = 0, moves = 0; };

static void insertionSort(List<int>& a, SortStats& s) {
    for (size_t i = 1; i < a.size(); ++i) {
        int x = a[i];
        size_t j = i;
        while (j > 0) {
            ++s.cmp;
            if (a[j - 1] <= x) break;
            a[j] = a[j - 1];
            ++s.moves;
            --j;
        }
        a[j] = x;
    }
}

static void mergeRec(List<int>& a, List<int>& tmp, int lo, int hi, SortStats& s) {
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeRec(a, tmp, lo, mid, s);
    mergeRec(a, tmp, mid, hi, s);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        ++s.cmp;
        tmp[k++] = a[i] <= a[j] ? a[i++] : a[j++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (int t = lo; t < hi; ++t) { a[t] = tmp[t]; ++s.moves; }
}
static void mergeSort(List<int>& a, SortStats& s) {
    List<int> tmp;
    tmp.resize(a.size());
    mergeRec(a, tmp, 0, (int)a.size(), s);
}

// quicksort: median-of-three pivot placed at the floor-middle index, Hoare
// partition (floor-middle pivot guarantees j < hi - 1, so both sides shrink),
// recurse on the smaller side to keep the stack O(log n)
static void quickRec(List<int>& a, int lo, int hi, SortStats& s) {
    while (hi - lo > 1) {
        int mid = lo + (hi - 1 - lo) / 2;
        // order a[lo], a[mid], a[hi-1] so the median sits at mid
        if (a[mid] < a[lo]) { swapVals(a[mid], a[lo]); s.moves += 3; }
        if (a[hi - 1] < a[lo]) { swapVals(a[hi - 1], a[lo]); s.moves += 3; }
        if (a[hi - 1] < a[mid]) { swapVals(a[hi - 1], a[mid]); s.moves += 3; }
        s.cmp += 3;
        int pivot = a[mid];
        int i = lo - 1, j = hi;
        while (true) {
            do { ++i; ++s.cmp; } while (a[i] < pivot);
            do { --j; ++s.cmp; } while (a[j] > pivot);
            if (i >= j) break;
            swapVals(a[i], a[j]);
            s.moves += 3;
        }
        if (j + 1 - lo < hi - (j + 1)) { quickRec(a, lo, j + 1, s); lo = j + 1; }
        else { quickRec(a, j + 1, hi, s); hi = j + 1; }
    }
}
static void quickSort(List<int>& a, SortStats& s) { quickRec(a, 0, (int)a.size(), s); }

// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : ".";
    List<Table> tables;
    const int sizes[] = {100, 1000, 10000};

    // ---- 1. Height comparison -------------------------------------------------
    {
        Table t{"Experiment 1 - Final height (BST vs AVL)", "Height counts nodes on the longest path (leaf = 1). "
                "log2(n+1) is the minimum possible height.",
                {"n", "input", "BST height", "AVL height", "log2(n+1)", "1.44 log2(n+2)"}};
        for (int n : sizes)
            for (std::string kind : List<std::string>{"sorted", "random"}) {
                auto keys = kind == "sorted" ? sortedKeys(n) : randomKeys(n, 42);
                BST b = BST::fromKeys(keys);
                AVLTree a = AVLTree::fromKeys(keys);
                t.rows.push_back({std::to_string(n), kind, std::to_string(nodeHeight(b.root())),
                                  std::to_string(nodeHeight(a.root())), fmt(std::log2(n + 1.0), 1),
                                  fmt(1.44 * std::log2(n + 2.0), 1)});
            }
        tables.push_back(t);
    }

    // ---- 2. Search cost -------------------------------------------------------
    {
        Table t{"Experiment 2 - Search cost (10,000 random searches)",
                "Average key comparisons per search and total time for all 10,000 searches (median of 3 runs).",
                {"n", "input", "BST avg cmp", "AVL avg cmp", "BST time (ms)", "AVL time (ms)"}};
        for (int n : sizes)
            for (std::string kind : List<std::string>{"sorted", "random"}) {
                auto keys = kind == "sorted" ? sortedKeys(n) : randomKeys(n, 7);
                BST b = BST::fromKeys(keys);
                AVLTree a = AVLTree::fromKeys(keys);
                Rng rng(99);
                List<int> q;
                q.resize(10000);
                for (int& x : q) x = 1 + (int)(rng() % (unsigned)n);
                b.comparisons = a.comparisons = 0;
                for (int x : q) { b.search(x); a.search(x); }
                double bc = b.comparisons / 10000.0, ac = a.comparisons / 10000.0;
                volatile int sink = 0;
                double bt = timeIt(3, [&] { for (int x : q) sink += b.search(x); });
                double at = timeIt(3, [&] { for (int x : q) sink += a.search(x); });
                t.rows.push_back({std::to_string(n), kind, fmt(bc), fmt(ac), fmt(bt, 3), fmt(at, 3)});
            }
        tables.push_back(t);
    }

    // ---- 3. Rotation count ----------------------------------------------------
    {
        Table t{"Experiment 3 - AVL rotations",
                "Primitive rotations (a double rotation counts 2). Deletes remove every key in random order.",
                {"n", "input", "rot / insert", "rot / delete", "max rot in one delete", "rebalances / delete"}};
        for (int n : sizes)
            for (std::string kind : List<std::string>{"sorted", "random"}) {
                auto keys = kind == "sorted" ? sortedKeys(n) : randomKeys(n, 3);
                AVLTree a;
                for (int k : keys) a.insert(k);
                double perIns = (double)a.rotations / n;
                auto del = randomKeys(n, 11);
                long long before = a.rotations, maxOne = 0, reb0 = a.rebalances;
                for (int k : del) {
                    long long r0 = a.rotations;
                    a.remove(k);
                    maxOne = maxOf(maxOne, a.rotations - r0);
                }
                double perDel = (double)(a.rotations - before) / n;
                double rebDel = (double)(a.rebalances - reb0) / n;
                t.rows.push_back({std::to_string(n), kind, fmt(perIns, 3), fmt(perDel, 3), std::to_string(maxOne), fmt(rebDel, 3)});
            }
        tables.push_back(t);
    }

    // ---- 4. Order statistics --------------------------------------------------
    {
        Table t{"Experiment 4 - Order statistics (1,000 kth queries)",
                "AVL kth walks down using subtree sizes, O(log n). BST kthSmallest is an inorder scan, O(k) = O(n).",
                {"n", "AVL kth time (ms)", "BST inorder-scan time (ms)", "speed-up"}};
        for (int n : sizes) {
            auto keys = randomKeys(n, 5);
            AVLTree a = AVLTree::fromKeys(keys);
            BST b = BST::fromKeys(keys);
            Rng rng(17);
            List<int> ks;
            ks.resize(1000);
            for (int& k : ks) k = 1 + (int)(rng() % (unsigned)n);
            volatile int sink = 0;
            double at = timeIt(3, [&] { for (int k : ks) sink += a.kth(k); });
            double bt = timeIt(3, [&] { for (int k : ks) sink += b.kthSmallest(k); });
            t.rows.push_back({std::to_string(n), fmt(at, 3), fmt(bt, 3), fmt(bt / maxOf(at, 1e-6), 1) + "x"});
        }
        tables.push_back(t);
    }

    // ---- 5. Heap construction -------------------------------------------------
    {
        Table t{"Experiment 5 - Bottom-up heap construction",
                "If construction is O(n), comparisons/n and swaps/n stay roughly constant as n grows "
                "(theory: swaps < n, comparisons < 2n). Time is the median of 5 runs.",
                {"n", "input", "time (ms)", "comparisons", "swaps", "cmp / n", "swaps / n"}};
        for (int n : List<int>{100, 1000, 10000, 100000, 1000000})
            for (std::string kind : List<std::string>{"random", "ascending", "descending"}) {
                List<int> a = kind == "random" ? randomKeys(n, 8) : sortedKeys(n);
                if (kind == "descending") reverseList(a);
                MaxHeap h;
                h.buildMaxHeap(a);
                long long c = h.comparisons, s = h.swaps;
                double ms = timeIt(5, [&] { MaxHeap g; g.buildMaxHeap(a); });
                t.rows.push_back({std::to_string(n), kind, fmt(ms, 3), std::to_string(c), std::to_string(s),
                                  fmt((double)c / n, 3), fmt((double)s / n, 3)});
            }
        tables.push_back(t);
    }

    // ---- 6. Heap Sort ---------------------------------------------------------
    {
        Table t{"Experiment 6 - Heap Sort",
                "comparisons / (n log2 n) staying near a constant (about 2) shows O(n log n) on every input class.",
                {"n", "input", "time (ms)", "comparisons", "swaps", "cmp / (n log2 n)"}};
        for (int n : sizes)
            for (std::string kind : List<std::string>{"random", "sorted", "reverse", "duplicates"}) {
                List<int> a;
                if (kind == "random") a = randomKeys(n, 21);
                else if (kind == "sorted") a = sortedKeys(n);
                else if (kind == "reverse") { a = sortedKeys(n); reverseList(a); }
                else { Rng r(4); a.resize(n); for (int& x : a) x = (int)(r() % 10); }
                MaxHeap h;
                auto res = h.heapSort(a);
                if (!isSortedAsc(res)) { std::cerr << "HEAP SORT FAILED\n"; return 1; }
                double ms = timeIt(5, [&] { MaxHeap g; g.heapSort(a); });
                t.rows.push_back({std::to_string(n), kind, fmt(ms, 3), std::to_string(h.comparisons),
                                  std::to_string(h.swaps), fmt(h.comparisons / (n * std::log2((double)n)), 3)});
            }
        tables.push_back(t);
    }

    // ---- 7. Sorting comparison ------------------------------------------------
    {
        Table t{"Experiment 7 - Heap Sort vs other course sorting algorithms",
                "Moves = element writes (a swap counts 3). Auxiliary space: heap/quick/insertion sort are in-place "
                "(quick sort uses an O(log n) recursion stack); merge sort needs an O(n) buffer.",
                {"n", "input", "algorithm", "time (ms)", "comparisons", "moves", "aux space"}};
        struct Algo { const char* name; const char* space; void (*f)(List<int>&, SortStats&); };
        List<Algo> algos;
        algos.push_back(Algo{"Heap Sort", "O(1)", [](List<int>& a, SortStats& s) {
            MaxHeap h; a = h.heapSort(a); s.cmp = h.comparisons; s.moves = 3 * h.swaps; }});
        algos.push_back(Algo{"Merge Sort", "O(n)", mergeSort});
        algos.push_back(Algo{"Quick Sort", "O(log n)", quickSort});
        algos.push_back(Algo{"Insertion Sort", "O(1)", insertionSort});
        for (int n : sizes)
            for (std::string kind : List<std::string>{"random", "sorted", "reverse"}) {
                List<int> base = kind == "random" ? randomKeys(n, 77) : sortedKeys(n);
                if (kind == "reverse") reverseList(base);
                for (auto& al : algos) {
                    List<int> a = base;
                    SortStats s;
                    al.f(a, s);
                    if (!isSortedAsc(a)) { std::cerr << al.name << " FAILED\n"; return 1; }
                    double ms = timeIt(3, [&] { List<int> c = base; SortStats z; al.f(c, z); });
                    t.rows.push_back({std::to_string(n), kind, al.name, fmt(ms, 3), std::to_string(s.cmp),
                                      std::to_string(s.moves), al.space});
                }
            }
        tables.push_back(t);
    }

    // ---- output ---------------------------------------------------------------
    std::ofstream md(out + "/benchmark_results.md");
    md << "# Vault Heist - Benchmark Results (Section 10)\n\n"
       << "Generated by `vault_bench`. Event recording disabled, no GUI. Release build recommended (-O2).\n\n";
    int idx = 1;
    for (auto& t : tables) {
        md << "## " << t.title << "\n\n" << t.note << "\n\n|";
        for (auto& h : t.header) md << " " << h << " |";
        md << "\n|";
        for (size_t i = 0; i < t.header.size(); ++i) md << "---|";
        md << "\n";
        for (auto& r : t.rows) {
            md << "|";
            for (auto& c : r) md << " " << c << " |";
            md << "\n";
        }
        md << "\n";
        std::ofstream csv(out + "/bench_" + std::to_string(idx++) + ".csv");
        for (size_t i = 0; i < t.header.size(); ++i) csv << (i ? "," : "") << t.header[i];
        csv << "\n";
        for (auto& r : t.rows) {
            for (size_t i = 0; i < r.size(); ++i) csv << (i ? "," : "") << r[i];
            csv << "\n";
        }
        std::cout << t.title << ": " << t.rows.size() << " rows\n";
    }
    std::cout << "Wrote " << out << "/benchmark_results.md and bench_*.csv\n";
    return 0;
}
