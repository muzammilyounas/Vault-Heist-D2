#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include <fstream>
#include <iostream>
#include "Theme.h"
#include "Cartoon.h"

// Look for a folder next to the working directory or a few levels up. A folder
// counts as found when a known file inside it can be opened.
static std::string findDir(const std::string& name, const std::string& probeFile) {
    const char* prefixes[] = {"", "../", "../../", "../../../"};
    for (const char* pre : prefixes) {
        std::string p = std::string(pre) + name;
        std::ifstream f(p + "/" + probeFile);
        if (f) return p;
    }
    return name;
}

App::App() {
    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    window.create(sf::VideoMode(1360, 820), "Vault Heist: The Living Vault", sf::Style::Default, cs);
    window.setFramerateLimit(60);
    uiView_ = window.getDefaultView();
    std::string assets = findDir("assets", "DejaVuSans.ttf");
    if (!fonts.load(assets)) loadError = "Could not load fonts from " + assets + "/ (DejaVuSans.ttf)";
    std::string err;
    if (!levels.loadFolder(findDir("levels", "act1.json"), err)) loadError += (loadError.empty() ? "" : "\n") + err;
    save.load();
    leaderboard.load();
}

bool App::unlocked(const std::string& id) const {
    const auto& c = levels.campaign();
    for (size_t i = 0; i < c.size(); ++i) {
        if (c[i].id != id) continue;
        return i == 0 || save.stars(c[i - 1].id) > 0;
    }
    return false;
}

bool App::campaignComplete() const {
    const auto& c = levels.campaign();
    if (c.empty()) return false;
    for (size_t i = 0; i < c.size(); ++i)
        if (save.stars(c[i].id) <= 0) return false;
    return true;
}

int App::run() {
    screen_ = makeMenu();
    sf::Clock clock;
    while (window.isOpen() && !quit_) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) { quit_ = true; break; }
            if (e.type == sf::Event::Resized) {
                uiView_ = sf::View(sf::FloatRect(0.f, 0.f, (float)e.size.width, (float)e.size.height));
            }
            if (e.type == sf::Event::MouseMoved)
                mouse = window.mapPixelToCoords(sf::Vector2i(e.mouseMove.x, e.mouseMove.y), uiView_);
            if (e.type == sf::Event::MouseButtonPressed || e.type == sf::Event::MouseButtonReleased)
                mouse = window.mapPixelToCoords(sf::Vector2i(e.mouseButton.x, e.mouseButton.y), uiView_);
            screen_->handle(e);
            if (next_) break;
        }
        double dt = clock.restart().asSeconds();
        if (dt > 0.1) dt = 0.1;
        if (next_) { screen_ = mv(next_); fade_ = 0; continue; }
        screen_->update(dt);
        if (next_) { screen_ = mv(next_); fade_ = 0; continue; }
        time_ += dt;
        window.clear(Theme::Background());
        window.setView(uiView_);
        Cartoon::nightScene(window, fonts.bold, size(), time_, screen_->showBank());
        screen_->draw(window);
        window.setView(uiView_);
        if (!loadError.empty()) {
            drawPanel(window, sf::FloatRect(20, size().y - 90, size().x - 40, 70), sf::Color(80, 20, 20), Theme::Error());
            drawWrapped(window, fonts.regular, "Setup problem: " + loadError, 30, size().y - 82, 14, Theme::Text(), size().x - 60);
        }
        fade_ += dt;
        if (fade_ < 0.3) {                         // smooth fade-in after every screen change
            sf::RectangleShape veil(size());
            veil.setFillColor(sf::Color(8, 8, 14, (sf::Uint8)(255.0 * (1.0 - fade_ / 0.3))));
            window.draw(veil);
        }
        window.display();
    }
    persist();
    leaderboard.save();
    window.close();
    return 0;
}

// ---------------------------------------------------------------------------
void Canvas::setArea(sf::FloatRect a, sf::Vector2u ws) {
    area = a;
    view.setViewport(sf::FloatRect(a.left / ws.x, a.top / ws.y, a.width / ws.x, a.height / ws.y));
    sf::Vector2f c = view.getCenter();
    view.setSize(a.width * zoom, a.height * zoom);
    view.setCenter(c);
}

void Canvas::fit(const List<NodePos>& pos, float margin) {
    float x0, y0, x1, y1;
    LayoutEngine::bounds(pos, x0, y0, x1, y1);
    float w = (x1 - x0) + 2 * margin, h = (y1 - y0) + 2 * margin;
    float z = maxOf(w / area.width, h / area.height);
    if (z < 0.6f) z = 0.6f;
    zoom = z;
    view.setSize(area.width * zoom, area.height * zoom);
    view.setCenter((x0 + x1) / 2.f, (y0 + y1) / 2.f + 10.f);
}

void Canvas::zoomAt(sf::RenderWindow& w, sf::Vector2i pixel, float factor) {
    sf::Vector2f before = w.mapPixelToCoords(pixel, view);
    float nz = zoom * factor;
    if (nz < 0.25f || nz > 12.f) return;
    zoom = nz;
    view.zoom(factor);
    sf::Vector2f after = w.mapPixelToCoords(pixel, view);
    view.move(before - after);
}

void Canvas::panTo(sf::RenderWindow& w, sf::Vector2i p) {
    if (!panning) return;
    sf::Vector2f a = w.mapPixelToCoords(panLast, view), b = w.mapPixelToCoords(p, view);
    view.move(a - b);
    panLast = p;
}

void drawEventLog(sf::RenderTarget& t, const Fonts& f, sf::FloatRect r, const List<std::string>& history,
                  const AnimationController& anim) {
    drawPanel(t, r, Theme::Panel(), Theme::PanelEdge());
    drawText(t, f.bold, "EVENT LOG", r.left + 10, r.top + 6, 13, Theme::Gold());
    float lineH = 17.f;
    int maxLines = (int)((r.height - 30) / lineH);
    List<Pair<std::string, int>> lines;   // text, 0 normal / 1 current / 2 future
    for (auto& h : history) lines.push_back({h, 0});
    if (anim.active()) {
        const auto& fr = anim.frames();
        for (size_t i = 1; i < fr.size(); ++i)
            lines.push_back({fr[i].text, i == anim.index() ? 1 : (i > anim.index() ? 2 : 0)});
    }
    // keep the current line visible
    int cur = (int)lines.size() - 1;
    for (int i = 0; i < (int)lines.size(); ++i) if (lines[i].second == 1) cur = i;
    int start = maxOf(0, minOf(cur - maxLines / 2, (int)lines.size() - maxLines));
    float y = r.top + 26;
    for (int i = start; i < (int)lines.size() && i < start + maxLines; ++i) {
        sf::Color c = lines[i].second == 1 ? Theme::Gold() : lines[i].second == 2 ? sf::Color(90, 90, 100) : Theme::Text();
        std::string s = (lines[i].second == 1 ? "\xE2\x96\xB6 " : "  ") + lines[i].first;
        if (s.size() > 120) s = s.substr(0, 117) + "...";
        drawText(t, f.regular, s, r.left + 10, y, 13, c);
        y += lineH;
    }
}
