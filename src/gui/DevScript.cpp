#ifdef VH_DEV
#include "DevScript.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include "App.h"
#include "GraphRenderer.h"

bool DevScript::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        size_t a = 0;
        while (a < line.size() && (line[a] == ' ' || line[a] == '\t' || line[a] == '\r')) ++a;
        if (a >= line.size() || line[a] == '#') continue;
        Cmd c;
        std::string cur;
        for (size_t i = a; i <= line.size(); ++i) {
            char ch = i < line.size() ? line[i] : ' ';
            if (ch == ' ' || ch == '\t' || ch == '\r') {
                if (!cur.empty()) { c.w.push_back(cur); cur.clear(); }
            } else cur += ch;
        }
        if (c.w.empty()) continue;
        size_t sp = line.find(' ', a);
        c.rest = sp == std::string::npos ? std::string() : line.substr(sp + 1);
        cmds_.push_back(c);
    }
    active_ = true;
    std::cout << std::unitbuf;                                // flush every line at once (so a crash does not swallow the log)
    return true;
}

int DevScript::num(const Cmd& c, size_t i, int dflt) {
    return i < c.w.size() ? std::atoi(c.w[i].c_str()) : dflt;
}

void DevScript::tick(App& app) {
    if (!active_) return;
    if (glide_) { stepGlide(app); return; }
    if (wait_ > 0) { --wait_; return; }
    while (pc_ < cmds_.size()) {
        Cmd c = cmds_[pc_++];
        bool used = exec(app, c);
        if (used || glide_) return;                           // a click that is still gliding there must finish before the next command
    }
    app.win_.close();                                         // script finished
}

void DevScript::stepGlide(App& app) {
    sf::Vector2f d = target_ - shown_;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    float step = len * 0.14f;
    if (step < 7.f) step = 7.f;
    if (len <= step) {                                        // arrived
        shown_ = target_;
        mouse_ = target_;
        glide_ = false;
        if (clickAfter_) { ripple_ = 0.f; rippleAt_ = target_; clickNow(app, target_); wait_ = 24; }
        else wait_ = 6;
        return;
    }
    shown_ += d / len * step;
    mouse_ = shown_;                                          // the hover glow follows the pointer
}

void DevScript::moveTo(sf::Vector2f p) {
    if (!cursorOn_) { mouse_ = p; return; }
    target_ = p;
    glide_ = true;
    clickAfter_ = false;
}

void DevScript::drawCursor(sf::RenderWindow& win) {
    if (ripple_ >= 0.f) {                                     // click ripple
        ripple_ += 1.f / 60.f;
        if (ripple_ > 0.45f) ripple_ = -1.f;
        else {
            float k = ripple_ / 0.45f;
            sf::CircleShape r(10.f + 46.f * k, 24);
            r.setOrigin(r.getRadius(), r.getRadius());
            r.setPosition(rippleAt_);
            r.setFillColor(sf::Color(255, 220, 90, (sf::Uint8)(70.f * (1.f - k))));
            r.setOutlineThickness(3.f);
            r.setOutlineColor(sf::Color(255, 220, 90, (sf::Uint8)(230.f * (1.f - k))));
            win.draw(r);
        }
    }
    sf::ConvexShape arrow(7);                                 // a white arrow with a dark outline, tip at the pointer position
    const float pts[7][2] = {{0.f, 0.f}, {0.f, 24.f}, {6.f, 18.f}, {10.f, 28.f}, {14.f, 26.f}, {10.f, 17.f}, {18.f, 17.f}};
    for (int i = 0; i < 7; ++i) arrow.setPoint((size_t)i, sf::Vector2f(shown_.x + pts[i][0], shown_.y + pts[i][1]));
    arrow.setFillColor(sf::Color(250, 250, 250));
    arrow.setOutlineThickness(2.f);
    arrow.setOutlineColor(sf::Color(20, 20, 30));
    win.draw(arrow);
}

void DevScript::afterDraw(sf::RenderWindow& win) {
    if (cursorOn_) drawCursor(win);
    if (shotPath_.empty()) return;
    sf::Texture t;
    t.create(win.getSize().x, win.getSize().y);
    t.update(win);                                            // copy of what was just drawn
    if (!t.copyToImage().saveToFile(shotPath_)) std::cout << "[dev] could not save " << shotPath_ << "\n";
    else std::cout << "[dev] saved " << shotPath_ << "\n";
    shotPath_.clear();
}

void DevScript::clickAt(App& app, sf::Vector2f p) {
    if (cursorOn_) { target_ = p; glide_ = true; clickAfter_ = true; return; }      // the pointer glides there, then stepGlide() clicks
    clickNow(app, p);
}

void DevScript::clickNow(App& app, sf::Vector2f p) {        // p in GAME coordinates: converted to a window pixel, like a real click
    mouse_ = p;
    sf::Vector2i px = app.win_.mapCoordsToPixel(p);
    sf::Event e;
    e.type = sf::Event::MouseButtonPressed;
    e.mouseButton.button = sf::Mouse::Left;
    e.mouseButton.x = px.x;
    e.mouseButton.y = px.y;
    app.handle(e);
}

bool DevScript::exec(App& app, const Cmd& c) {
    const std::string& cmd = c.w[0];
    if (cmd == "wait") { wait_ = num(c, 1, 1); return true; }
    if (cmd == "shot") { shotPath_ = word(c, 1); return true; }
    if (cmd == "quit") { app.win_.close(); pc_ = cmds_.size(); return true; }
    if (cmd == "print") { std::cout << c.rest << "\n"; return false; }
    if (cmd == "info") { info(app); return false; }
    if (cmd == "click") { clickAt(app, sf::Vector2f((float)num(c, 1), (float)num(c, 2))); return false; }         // game coordinates (1280 x 780)
    if (cmd == "clickpx") {                                                                                         // a raw window pixel (to test resized windows)
        sf::Event e;
        e.type = sf::Event::MouseButtonPressed;
        e.mouseButton.button = sf::Mouse::Left;
        e.mouseButton.x = num(c, 1);
        e.mouseButton.y = num(c, 2);
        mouse_ = app.logical(num(c, 1), num(c, 2));
        app.handle(e);
        return false;
    }
    if (cmd == "resize") { app.win_.setSize(sf::Vector2u((unsigned)num(c, 1, 1280), (unsigned)num(c, 2, 780))); app.applyView(); return false; }
    if (cmd == "fullscreen") { app.toggleFullscreen(); return false; }
    if (cmd == "move") { moveTo(sf::Vector2f((float)num(c, 1), (float)num(c, 2))); return false; }
    if (cmd == "cursor") { cursorOn_ = word(c, 1) != "off"; shown_ = mouse_.x == 0.f && mouse_.y == 0.f ? shown_ : mouse_; return false; }
    if (cmd == "fps") { app.win_.setFramerateLimit((unsigned)num(c, 1, 60)); return false; }
    if (cmd == "hover") {
        std::string name = c.rest;
        while (!name.empty() && (name[name.size() - 1] == ' ' || name[name.size() - 1] == '\r')) name.pop_back();
        List<Button> bs = app.buttons();
        for (size_t i = 0; i < bs.size(); ++i)
            if (bs[i].id == name || bs[i].label == name) { moveTo(sf::Vector2f(bs[i].rect.left + bs[i].rect.width / 2.f, bs[i].rect.top + bs[i].rect.height / 2.f)); return false; }
        std::cout << "[dev] no button '" << name << "' on this screen\n";
        return false;
    }
    if (cmd == "key") {
        std::string k = word(c, 1);
        sf::Event e;
        e.type = sf::Event::KeyPressed;
        e.key.code = k == "Escape" ? sf::Keyboard::Escape : k == "Space" ? sf::Keyboard::Space : k == "R" ? sf::Keyboard::R :
                     k == "Right" ? sf::Keyboard::Right : k == "Return" ? sf::Keyboard::Return : k == "M" ? sf::Keyboard::M : sf::Keyboard::Unknown;
        if (k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z') e.key.code = (sf::Keyboard::Key)(sf::Keyboard::A + (k[0] - 'A'));        // any capital letter (H = hint ...)
        if (k.size() >= 2 && k[0] == 'F' && k[1] >= '0' && k[1] <= '9') e.key.code = (sf::Keyboard::Key)(sf::Keyboard::F1 + (std::atoi(k.c_str() + 1) - 1));       // F1 .. F12
        app.handle(e);
        return false;
    }
    if (cmd == "button") {
        std::string name = c.rest;                                // the whole rest of the line, so "Run pass" works
        while (!name.empty() && (name[name.size() - 1] == ' ' || name[name.size() - 1] == '\r')) name.pop_back();
        List<Button> bs = app.buttons();
        for (size_t i = 0; i < bs.size(); ++i)
            if (bs[i].id == name || bs[i].label == name) {
                clickAt(app, sf::Vector2f(bs[i].rect.left + bs[i].rect.width / 2.f, bs[i].rect.top + bs[i].rect.height / 2.f));
                return false;
            }
        std::cout << "[dev] no button '" << name << "' on this screen\n";
        return false;
    }
    if (cmd == "type") {                                                  // type letters (cheat codes): TEXT
        for (size_t i = 0; i < c.rest.size(); ++i) {
            char ch = c.rest[i];
            if (ch < 'A' || ch > 'Z') continue;
            sf::Event e;
            e.type = sf::Event::KeyPressed;
            e.key.code = (sf::Keyboard::Key)(sf::Keyboard::A + (ch - 'A'));
            app.handle(e);
        }
        return false;
    }
    if (cmd == "open") { app.startLevel(word(c, 1)); return false; }
    if (cmd == "creditsat") { app.creditsAge_ = (double)num(c, 1, 0); return false; }
    if (cmd == "grade") { app.introGrade_ = num(c, 1, 0) % IntroGrade::Count; return false; }                       // colour grade of the comics
    if (cmd == "cutscene") { app.startActScene(num(c, 1, 1), ""); return false; }          // play the cutscene of act N (then back to the map)
    if (cmd == "award") { app.save_.record(word(c, 1), num(c, 2, 3)); return false; }
    if (cmd == "vertex" || cmd == "edge") {
        if (!app.level_) { std::cout << "[dev] no mission is open\n"; return false; }
        const Graph& g = app.level_->graph();
        if (cmd == "vertex") {
            int v = g.indexOfLabel(word(c, 1));
            if (v < 0) { std::cout << "[dev] no district " << word(c, 1) << "\n"; return false; }
            clickAt(app, GraphRenderer::vertexPos(g, v, app.graphRect()));
            return false;
        }
        int u = g.indexOfLabel(word(c, 1)), v = g.indexOfLabel(word(c, 2));
        int e = (u >= 0 && v >= 0) ? g.findEdge(u, v) : -1;
        if (e < 0 && u >= 0 && v >= 0) e = g.findEdge(v, u);
        if (e < 0) { std::cout << "[dev] no street " << word(c, 1) << "-" << word(c, 2) << "\n"; return false; }
        sf::Vector2f a, b;
        GraphRenderer::edgeEnds(g, e, app.graphRect(), a, b);
        clickAt(app, sf::Vector2f((a.x + b.x) / 2.f, (a.y + b.y) / 2.f));
        return false;
    }
    if (cmd == "auto" || cmd == "autoall") {
        if (!app.level_) { std::cout << "[dev] no mission is open\n"; return false; }
        int n = cmd == "auto" ? num(c, 1, 1) : 5000;
        for (int i = 0; i < n && app.level_->status == LevelStatus::Playing; ++i) {
            if (!app.level_->autoPlay()) break;
            app.afterAction();
        }
        return false;
    }
    std::cout << "[dev] unknown command: " << cmd << "\n";
    return false;
}

void DevScript::info(App& app) const {
    std::string scr = app.screen_ == App::Scr::Menu ? "menu" : app.screen_ == App::Scr::Instructions ? "instructions" :
                      app.screen_ == App::Scr::Map ? "map" : app.screen_ == App::Scr::Play ? "play" : app.screen_ == App::Scr::Comic ? "comic" : app.screen_ == App::Scr::Preview ? "preview" : app.screen_ == App::Scr::Notebook ? "notebook" : app.screen_ == App::Scr::Credits ? "credits" : app.screen_ == App::Scr::Shop ? "shop" : app.screen_ == App::Scr::Cheats ? "cheats" : "result";
    std::cout << "[info] screen=" << scr;
    if (app.screen_ == App::Scr::Comic) std::cout << " panel=" << app.comic_.panel() + 1 << "/" << app.comic_.panelCount() << (app.comic_.running() ? "" : " (over)");
    if (app.level_) {
        const Level& L = *app.level_;
        std::string st = L.status == LevelStatus::Playing ? "playing" : L.status == LevelStatus::Won ? "WON" : "LOST";
        std::cout << " mission=" << L.def.id << " status=" << st << " heat=" << L.score.heat << "/" << L.score.capacity
                  << " mistakes=" << L.score.mistakes << " actions=" << L.actions << " stars=" << L.stars()
                  << (L.score.assisted ? " (assisted)" : "") << (L.score.cheated ? " (cheated)" : "") << (app.running_ ? " RUNNING" : "");
        std::cout << "\n  phase: " << L.phaseTitle() << "\n  objective: " << L.objective();
        if (!L.message.empty()) std::cout << "\n  message" << (L.messageIsError ? " (error)" : "") << ": " << L.message;
        List<std::string> p = L.panel();
        for (size_t i = 0; i < p.size(); ++i) std::cout << "\n  | " << p[i];
    }
    List<Button> bs = app.buttons();
    std::cout << "\n  buttons:";
    for (size_t i = 0; i < bs.size(); ++i)
        if (app.screen_ != App::Scr::Map || bs[i].id == "#back" || app.levels_.find(bs[i].id)) std::cout << " [" << bs[i].label << (bs[i].enabled ? "" : " (off)") << "]";
    std::cout << "\n";
}
#endif
