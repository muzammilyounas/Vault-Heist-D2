// Report view (optional feature of the assignment, Section 6.1): charts measured LIVE with the same model code the game uses
// (no GUI inside the measured code, event recording off). Tab 1: tree height versus n for BST and AVL (sorted and random inputs).
// Tab 2: Heap Sort time versus n for four input kinds, with comparison and swap counts in a table.
// The numbers are computed one data point per frame after the page opens, so the window never freezes.
#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include <cmath>
#include "../model/AVLTree.h"
#include "../model/BST.h"
#include "../model/MaxHeap.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

struct ReportCfg {
    static constexpr int kHeightN = 5, kHeapN = 3, kInputs = 4;
};
int heightNAt(int i) { const int v[ReportCfg::kHeightN] = {100, 300, 1000, 3000, 10000}; return v[i]; }
int heapNAt(int i) { const int v[ReportCfg::kHeapN] = {1000, 10000, 100000}; return v[i]; }

List<int> keysFor(int n, int kind, unsigned seed) {     // kind: 0 sorted, 1 random, 2 reverse, 3 duplicate-heavy
    List<int> a;
    for (int i = 1; i <= n; ++i) a.push_back(i);
    Rng rng(seed);
    if (kind == 1) shuffleList(a, rng);
    if (kind == 2) reverseList(a);
    if (kind == 3) for (size_t i = 0; i < a.size(); ++i) a[i] = 1 + (int)(rng() % 10u);
    return a;
}

struct Series {
    std::string name;
    sf::Color col;
    List<double> y;           // one value per x position (0 = not measured yet)
};

class ReportScreen : public Screen {
public:
    const char* pageName() const override { return "Report"; }
private:
    int tab_ = 0;                                  // 0 height chart, 1 heap sort chart
    List<Series> height_, heap_;
    List<std::string> heapTable_;                  // comparison / swap counts per measured point
    int job_ = 0;
    double t_ = 0;
    Button tabH{{}, "Height versus n", "h"}, tabS{{}, "Heap Sort time", "s"}, back{{}, "Back", "back"};

    static int totalJobs() { return ReportCfg::kHeightN * 4 + ReportCfg::kHeapN * ReportCfg::kInputs; }

    void initSeries() {
        const sf::Color gold = Theme::Gold(), red = Theme::Red(), ok = Theme::Ok(), blue = Theme::Visit();
        height_.clear();
        const char* hn[5] = {"BST, sorted input", "BST, random input", "AVL, sorted input", "AVL, random input", "ideal: log2(n+1)"};
        const sf::Color hc[5] = {red, sf::Color(255, 160, 70), ok, blue, sf::Color(220, 220, 230)};
        for (int i = 0; i < 5; ++i) { Series s; s.name = hn[i]; s.col = hc[i]; s.y.assign(ReportCfg::kHeightN, 0.0); height_.push_back(s); }
        heap_.clear();
        const char* sn[4] = {"sorted", "random", "reverse-sorted", "duplicate-heavy"};
        const sf::Color sc[4] = {gold, blue, red, ok};
        for (int i = 0; i < 4; ++i) { Series s; s.name = sn[i]; s.col = sc[i]; s.y.assign(ReportCfg::kHeapN, 0.0); heap_.push_back(s); }
        for (int i = 0; i < ReportCfg::kHeightN; ++i) height_[4].y[(size_t)i] = std::log2((double)heightNAt(i) + 1.0);   // exact, no measuring needed
    }

    // measure one data point (called once per frame)
    void runJob(int j) {
        const int hj = ReportCfg::kHeightN * 4;
        if (j < hj) {
            int ni = j / 4, k = j % 4;                       // k: 0 BST sorted, 1 BST random, 2 AVL sorted, 3 AVL random
            List<int> keys = keysFor(heightNAt(ni), (k % 2 == 0) ? 0 : 1, 7u + (unsigned)ni);
            double h = k < 2 ? (double)BST::fromKeys(keys).height() : (double)AVLTree::fromKeys(keys).height();
            height_[(size_t)k].y[(size_t)ni] = h;
        } else {
            int q = j - hj, ni = q / ReportCfg::kInputs, k = q % ReportCfg::kInputs;
            // kinds in the legend order: sorted, random, reverse, duplicates
            const int kindOf[4] = {0, 1, 2, 3};
            List<int> keys = keysFor(heapNAt(ni), kindOf[k], 11u + (unsigned)ni);
            double best = 1e30;
            long long cmp = 0, swp = 0;
            for (int rep = 0; rep < 3; ++rep) {              // best of three runs: less noise
                MaxHeap h;
                sf::Clock c;
                h.heapSort(keys);
                double ms = (double)c.getElapsedTime().asMicroseconds() / 1000.0;
                if (ms < best) best = ms;
                cmp = h.comparisons;
                swp = h.swaps;
            }
            heap_[(size_t)k].y[(size_t)ni] = best < 0.001 ? 0.001 : best;
            heapTable_.push_back("n = " + std::to_string(heapNAt(ni)) + ", " + heap_[(size_t)k].name + ": " + std::to_string(cmp) + " comparisons, " +
                                 std::to_string(swp) + " swaps, " + std::to_string((int)(best * 1000.0)) + " us");
        }
    }

    // ---- drawing ----------------------------------------------------------------------------------------------------------------
    static double lg(double v) { return std::log10(v < 1e-9 ? 1e-9 : v); }

    void chart(sf::RenderWindow& w, sf::FloatRect r, const List<std::string>& xl, const List<Series>& ss, const std::string& yTitle, const std::string& xTitle) {
        const Fonts& f = app.fonts;
        drawRoundRect(w, r, 10.f, sf::Color(24, 14, 16, 235), Theme::Ink(), 3.f);
        double lo = 1e30, hi = -1e30;
        for (auto& s : ss) for (size_t i = 0; i < s.y.size(); ++i) if (s.y[i] > 0.0) { if (s.y[i] < lo) lo = s.y[i]; if (s.y[i] > hi) hi = s.y[i]; }
        if (lo > hi) { lo = 1; hi = 10; }
        double dlo = std::floor(lg(lo)), dhi = std::ceil(lg(hi));
        if (dhi <= dlo) dhi = dlo + 1;
        sf::FloatRect pl(r.left + 78.f, r.top + 22.f, r.width - 100.f, r.height - 104.f);       // plot area
        for (int d = (int)dlo; d <= (int)dhi; ++d) {                                           // decade grid lines (logarithmic y axis)
            float y = pl.top + pl.height * (float)(1.0 - (d - dlo) / (dhi - dlo));
            sf::RectangleShape gl(sf::Vector2f(pl.width, 1.5f));
            gl.setPosition(pl.left, y);
            gl.setFillColor(sf::Color(255, 255, 255, 38));
            w.draw(gl);
            double val = std::pow(10.0, (double)d);
            std::string lab = val >= 1.0 ? std::to_string((long long)(val + 0.5)) : (val >= 0.1 ? "0.1" : val >= 0.01 ? "0.01" : "0.001");
            drawText(w, f.hud(), lab, pl.left - 10.f - textWidth(f.hud(), lab, 16), y - 10.f, 16, Theme::Dim());
        }
        size_t nx = xl.size();
        auto xAt = [&](size_t i) { return pl.left + (nx > 1 ? pl.width * 0.06f + pl.width * 0.88f * (float)i / (float)(nx - 1) : pl.width / 2.f); };
        auto yAt = [&](double v) { return pl.top + pl.height * (float)(1.0 - (lg(v) - dlo) / (dhi - dlo)); };
        for (size_t i = 0; i < nx; ++i) {
            drawText(w, f.hud(), xl[i], xAt(i), pl.top + pl.height + 8.f, 17, Theme::Text(), true);
            sf::RectangleShape tick(sf::Vector2f(1.5f, pl.height));
            tick.setPosition(xAt(i), pl.top);
            tick.setFillColor(sf::Color(255, 255, 255, 18));
            w.draw(tick);
        }
        drawText(w, f.regular, xTitle, pl.left + pl.width / 2.f, pl.top + pl.height + 30.f, 13, Theme::Dim(), true);
        drawText(w, f.regular, yTitle, r.left + 12.f, r.top + 3.f, 13, Theme::Dim());
        for (auto& s : ss) {
            sf::Vector2f prev;
            bool have = false;
            for (size_t i = 0; i < s.y.size(); ++i) {
                if (s.y[i] <= 0.0) { have = false; continue; }
                sf::Vector2f p(xAt(i), yAt(s.y[i]));
                if (have) {                                                     // thick segment with an ink border
                    sf::Vector2f d = p - prev;
                    float len = std::sqrt(d.x * d.x + d.y * d.y);
                    sf::RectangleShape seg(sf::Vector2f(len, 5.f));
                    seg.setOrigin(0.f, 2.5f);
                    seg.setPosition(prev);
                    seg.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
                    seg.setFillColor(s.col);
                    seg.setOutlineThickness(1.5f);
                    seg.setOutlineColor(Theme::Ink());
                    w.draw(seg);
                }
                prev = p;
                have = true;
            }
            for (size_t i = 0; i < s.y.size(); ++i) {                           // markers + value labels on top
                if (s.y[i] <= 0.0) continue;
                sf::CircleShape m(6.f, 20);
                m.setOrigin(6.f, 6.f);
                m.setPosition(xAt(i), yAt(s.y[i]));
                m.setFillColor(s.col);
                m.setOutlineThickness(2.f);
                m.setOutlineColor(Theme::Ink());
                w.draw(m);
            }
        }
        // legend
        float lx = r.left + 90.f, ly = r.top + r.height - 22.f;
        for (auto& s : ss) {
            sf::RectangleShape sw(sf::Vector2f(22.f, 8.f));
            sw.setPosition(lx, ly + 5.f);
            sw.setFillColor(s.col);
            sw.setOutlineThickness(1.5f);
            sw.setOutlineColor(Theme::Ink());
            w.draw(sw);
            drawText(w, f.regular, s.name, lx + 30.f, ly, 14, Theme::Text());
            lx += 44.f + textWidth(f.regular, s.name, 14);
        }
    }

public:
    explicit ReportScreen(App& a) : Screen(a) { initSeries(); }
    float backdropDim() const override { return 0.8f; }

    void layout() {
        float cx = app.size().x / 2.f;
        tabH.rect = sf::FloatRect(cx - 330.f, 76.f, 320.f, 42.f);
        tabS.rect = sf::FloatRect(cx + 10.f, 76.f, 320.f, 42.f);
        back.rect = sf::FloatRect(cx - 80.f, app.size().y - 52.f, 160.f, 40.f);
        tabH.highlight = tab_ == 0;
        tabS.highlight = tab_ == 1;
    }
    void handle(const sf::Event& e) override {
        layout();
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) app.switchTo(app.makeMenu());
            else if (e.key.code == sf::Keyboard::Left || e.key.code == sf::Keyboard::Right) tab_ = 1 - tab_;
        }
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (tabH.contains(app.mouse)) tab_ = 0;
            else if (tabS.contains(app.mouse)) tab_ = 1;
            else if (back.contains(app.mouse)) app.switchTo(app.makeMenu());
        }
    }
    void update(double dt) override {
        t_ += dt;
        if (t_ > 0.25 && job_ < totalJobs()) runJob(job_++);          // one data point per frame, after the page has appeared
    }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2.f;
        drawRole(w, f, TypeRole::Heading, "BENCHMARK REPORT", cx, 14, 40, true);
        tabH.draw(w, f, app.mouse);
        tabS.draw(w, f, app.mouse);
        sf::FloatRect cr(40.f, 132.f, app.size().x - 80.f, 440.f);
        if (tab_ == 0) {
            List<std::string> xl;
            for (int i = 0; i < ReportCfg::kHeightN; ++i) xl.push_back(std::to_string(heightNAt(i)));
            chart(w, cr, xl, height_, "tree height (nodes on the longest path, leaf = 1), log scale", "number of keys n");
            drawText(w, f.regular, "A sorted insert order turns the BST into a corridor (height n); the AVL tree stays within 1.44 log2(n+2).", cx, cr.top + cr.height + 14.f, 15, Theme::Text(), true);
        } else {
            List<std::string> xl;
            for (int i = 0; i < ReportCfg::kHeapN; ++i) xl.push_back(std::to_string(heapNAt(i)));
            chart(w, cr, xl, heap_, "Heap Sort time in milliseconds (best of 3), log scale", "number of elements n");
            drawText(w, f.regular, "O(n log n) for every input: ten times more elements cost a little more than ten times the time, whatever the order.", cx, cr.top + cr.height + 14.f, 15, Theme::Text(), true);
            size_t from = heapTable_.size() > 8 ? heapTable_.size() - 8 : 0;          // the latest eight measurements (largest n)
            for (size_t i = from; i < heapTable_.size(); ++i)
                drawText(w, f.regular, heapTable_[i], 60.f + (float)((i - from) % 2) * 640.f, cr.top + cr.height + 44.f + (float)((i - from) / 2) * 18.f, 13, Theme::Dim());
        }
        int done = job_ < totalJobs() ? job_ : totalJobs();
        if (done < totalJobs())
            drawText(w, f.regular, "Measuring on this machine ... " + std::to_string(done) + " / " + std::to_string(totalJobs()), cx, app.size().y - 86.f, 14, Theme::Gold(), true);
        else
            drawText(w, f.regular, "Measured live with the game's own model code (no GUI, events off). Left / Right switches the chart. Esc = back.", cx, app.size().y - 86.f, 14, Theme::Dim(), true);
        back.draw(w, f, app.mouse);
    }
};

} // namespace

Box<Screen> App::makeReport() { return makeBox<ReportScreen>(*this); }
