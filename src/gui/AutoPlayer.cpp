#include "AutoPlayer.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include "../core/Box.h"
#include "../model/Serializer.h"
#include "App.h"

int AutoPlayer::keyCode(const std::string& n) {
    if (n == "Space") return sf::Keyboard::Space;
    if (n == "Left") return sf::Keyboard::Left;
    if (n == "Right") return sf::Keyboard::Right;
    if (n == "Escape") return sf::Keyboard::Escape;
    if (n == "Enter") return sf::Keyboard::Enter;
    if (n == "Tab") return sf::Keyboard::Tab;
    if (n == "F1") return sf::Keyboard::F1;
    if (n == "F2") return sf::Keyboard::F2;
    if (n == "F3") return sf::Keyboard::F3;
    if (n == "F9") return sf::Keyboard::F9;
    if (n == "F10") return sf::Keyboard::F10;
    if (n == "F11") return sf::Keyboard::F11;
    if (n.size() == 1 && n[0] >= 'A' && n[0] <= 'Z') return sf::Keyboard::A + (n[0] - 'A');
    if (n.size() == 1 && n[0] >= '0' && n[0] <= '9') return sf::Keyboard::Num0 + (n[0] - '0');
    return sf::Keyboard::Unknown;
}

bool AutoPlayer::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        List<std::string> tok = Serializer::split(line);
        if (tok.empty() || tok[0][0] == '#') continue;
        Cmd c;
        c.name = tok[0];
        for (size_t i = 1; i < tok.size(); ++i) c.args.push_back(tok[i]);
        cmds_.push_back(c);
    }
    return true;
}

int AutoPlayer::num(const Cmd& c, size_t i) const {
    int v = 0;
    if (i < c.args.size()) Serializer::toInt(c.args[i], v);
    return v;
}

// A human-like mouse path: ease-in-out speed along a slightly curved line, ending with a short "aiming" pause.
void AutoPlayer::glide(const sf::Vector2f& from, int tx, int ty) {
    float dx = (float)tx - from.x, dy = (float)ty - from.y, d = std::sqrt(dx * dx + dy * dy);
    int n = (int)(12.f + d / 16.f);
    if (n > 42) n = 42;
    float nx = d > 1.f ? -dy / d : 0.f, ny = d > 1.f ? dx / d : 0.f;               // unit normal: the path bows a little to one side
    float bow = 0.06f * d * (((int)(from.x + from.y) % 2) ? 1.f : -1.f);
    for (int i = 1; i <= n; ++i) {
        float t = (float)i / (float)n, e = t * t * (3.f - 2.f * t), arc = std::sin(3.14159265f * t) * bow;
        push(Kind::Move, (int)(from.x + dx * e + nx * arc), (int)(from.y + dy * e + ny * arc), 0, 0, 1);
    }
    push(Kind::Move, tx, ty, 0, 0, 8);                                                // aim before clicking
}

void AutoPlayer::drawOverlay(sf::RenderTarget& t, sf::Vector2f m) const {
    if (!cursor_) return;
    long long age = frames_ - rippleAt_;
    if (age >= 0 && age < 26) {                                                       // expanding ring where the last click happened
        float k = (float)age / 26.f;
        sf::CircleShape ring(8.f + 30.f * k, 28);
        ring.setOrigin(ring.getRadius(), ring.getRadius());
        ring.setPosition(rippleAtPos_);
        ring.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)(50.f * (1.f - k))));
        ring.setOutlineThickness(3.f);
        ring.setOutlineColor(sf::Color(255, 214, 90, (sf::Uint8)(230.f * (1.f - k))));
        t.draw(ring);
    }
    float sc = (age >= 0 && age < 8) ? 0.86f : 1.f;                                   // the arrow dips while the button is down
    const sf::Vector2f pts[7] = {{0.f, 0.f}, {0.f, 19.f}, {4.6f, 14.8f}, {8.4f, 23.5f}, {11.6f, 22.f}, {7.8f, 13.6f}, {14.f, 13.6f}};
    for (int pass = 0; pass < 2; ++pass) {
        sf::ConvexShape a(7);
        for (int i = 0; i < 7; ++i) a.setPoint((size_t)i, sf::Vector2f(pts[i].x * sc, pts[i].y * sc));
        a.setPosition(m.x + (pass == 0 ? 2.f : 0.f), m.y + (pass == 0 ? 3.f : 0.f));
        a.setFillColor(pass == 0 ? sf::Color(0, 0, 0, 90) : sf::Color(255, 255, 255));
        a.setOutlineThickness(pass == 0 ? 0.f : 1.6f);
        a.setOutlineColor(sf::Color(20, 14, 14));
        t.draw(a);
    }
}

// turn one script command into timed actions (every action is followed by at least one frame)
void AutoPlayer::expand(App& app, const Cmd& c) {
    const std::string& n = c.name;
    int a = num(c, 0), b = num(c, 1), x = num(c, 2), y = num(c, 3);
    if (n == "wait") { wait_ = a > 0 ? a : 1; return; }
    if (n == "click" || n == "rclick") {
        int btn = n == "click" ? 0 : 1;
        if (cursor_) { glide(app.mouse, a, b); push(Kind::Press, a, b, btn, 0, 7); push(Kind::Release, a, b, btn, 0, 12); }
        else { push(Kind::Move, a, b, 0, 0, 2); push(Kind::Press, a, b, btn, 0, 2); push(Kind::Release, a, b, btn, 0, 3); }
    } else if (n == "move" || n == "hover") {
        if (cursor_) glide(app.mouse, a, b); else push(Kind::Move, a, b, 0, 0, 2);
    }
    else if (n == "drag" || n == "rdrag") {
        int btn = n == "drag" ? 0 : 1;
        push(Kind::Move, a, b, 0, 0, 2);
        push(Kind::Press, a, b, btn, 0, 2);
        for (int i = 1; i <= 10; ++i) push(Kind::Move, a + (x - a) * i / 10, b + (y - b) * i / 10, 0, 0, 1);
        push(Kind::Release, x, y, btn, 0, 4);
    } else if (n == "key") { push(Kind::Key, keyCode(word(c, 0)), 0, 0, 0, 3); }
    else if (n == "text") { for (char ch : word(c, 0)) push(Kind::Char, (int)ch, 0, 0, 0, 1); }
    else if (n == "type") {                                       // human typing: uneven pauses between the keys
        int i = 0;
        for (char ch : word(c, 0)) { push(Kind::Char, (int)ch, 0, 0, 0, 6 + ((i * 7 + 3) % 6)); ++i; }
    }
    else if (n == "cursor") { cursor_ = word(c, 0) != "off"; if (cursor_ && app.mouse.x < 1.f) app.mouse = sf::Vector2f(680.f, 400.f); }
    else if (n == "mark") { push(Kind::Mark, 0, 0, 0, 0, 1, 0.f, word(c, 0)); }
    else if (n == "typekeys") {                                  // like a keyboard: KeyPressed then TextEntered per letter
        int i = 0;
        for (char ch : word(c, 0)) {
            char up = (ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
            push(Kind::Key, keyCode(std::string(1, up)), 0, 0, 0, 1);
            push(Kind::Char, (int)ch, 0, 0, 0, cursor_ ? 6 + ((i * 5 + 2) % 6) : 2);          // demo mode: uneven, human typing speed
            ++i;
        }
    } else if (n == "wheel") {
        double d = 0;
        if (c.args.size() > 2) Serializer::toDouble(c.args[2], d);
        push(Kind::Wheel, a, b, 0, 0, 2, (float)d);
    } else if (n == "shot") { push(Kind::Shot, 0, 0, 0, 0, 1, 0.f, word(c, 0)); }
    else if (n == "screen" || n == "info" || n == "inside" || n == "zoom" || n == "size" || n == "windowinfo") { push(Kind::Print, 0, 0, 0, 0, 1, 0.f, n); }
    else if (n == "intro") { app.introSeen = false; }
    else if (n == "live") { app.window.setFramerateLimit(60); }
    else if (n == "fast") { app.window.setFramerateLimit(0); app.useFixedStep(true); }
    else if (n == "waitscreen") { waitName_ = word(c, 0); waitMax_ = c.args.size() > 1 ? num(c, 1) : 600; }
    else if (n == "autoshots") { shotPrefix_ = word(c, 0) == "-" ? std::string() : word(c, 0); }
    else if (n == "autolevel") {
        mistakes_ = a; hint_ = b != 0; fail_ = x != 0; pace_ = y > 0 ? y : 22;
        maxMoves_ = c.args.size() > 4 ? num(c, 4) : 3000;
        made_ = steps_ = moves_ = 0;
        hinted_ = false;
        inLevel_ = true;
    } else if (n == "quit") { push(Kind::Persist, 0, 0, 0, 0, 1); }
    else std::cout << "[autoplay] unknown command: " << n << "\n";
}

void AutoPlayer::run(App& app, const Act& a) {
    sf::Event e;
    switch (a.kind) {
        case Kind::Move: e.type = sf::Event::MouseMoved; e.mouseMove.x = a.a; e.mouseMove.y = a.b; app.dispatch(e); break;
        case Kind::Press: case Kind::Release:
            if (cursor_ && a.kind == Kind::Press) { rippleAt_ = frames_; rippleAtPos_ = sf::Vector2f((float)a.a, (float)a.b); }
            e.type = a.kind == Kind::Press ? sf::Event::MouseButtonPressed : sf::Event::MouseButtonReleased;
            e.mouseButton.button = a.c == 0 ? sf::Mouse::Left : sf::Mouse::Right; e.mouseButton.x = a.a; e.mouseButton.y = a.b;
            app.dispatch(e);
            break;
        case Kind::Key:
            e.type = sf::Event::KeyPressed; e.key.code = (sf::Keyboard::Key)a.a;
            e.key.alt = e.key.control = e.key.shift = e.key.system = false;
            app.dispatch(e);
            break;
        case Kind::Char: e.type = sf::Event::TextEntered; e.text.unicode = (sf::Uint32)a.a; app.dispatch(e); break;
        case Kind::Wheel:
            e.type = sf::Event::MouseWheelScrolled; e.mouseWheelScroll.wheel = sf::Mouse::VerticalWheel; e.mouseWheelScroll.delta = a.f;
            e.mouseWheelScroll.x = a.a; e.mouseWheelScroll.y = a.b;
            app.dispatch(e);
            break;
        case Kind::Shot: {
            sf::Texture t;
            t.create(app.window.getSize().x, app.window.getSize().y);
            t.update(app.window);
            t.copyToImage().saveToFile(a.s);
            std::cout << "[shot] " << a.s << "  screen=" << (app.screen() ? app.screen()->pageName() : "none") << "\n";
            break;
        }
        case Kind::Print: {
            Screen* s = app.screen();
            if (a.s == "screen") std::cout << "[screen] " << (s ? s->pageName() : "none") << "\n";
            else if (a.s == "info") std::cout << "[info] " << (s ? s->autoInfo() : "") << "\n";
            else if (a.s == "inside") std::cout << "[inside] " << (s && s->graphInsideView() ? "OK" : "OUTSIDE") << "\n";
            else if (a.s == "zoom") std::cout << "[zoom] " << (s ? s->canvasZoom() : -1.f) << "\n";
            else if (a.s == "windowinfo") {
                sf::Vector2i p = app.window.getPosition();
                sf::VideoMode d = sf::VideoMode::getDesktopMode();
                std::cout << "[window] content position " << p.x << "," << p.y << "  size " << app.window.getSize().x << "x" << app.window.getSize().y << "  desktop " << d.width << "x" << d.height << "\n";
            }
            else std::cout << "[size] " << app.window.getSize().x << "x" << app.window.getSize().y << "\n";
            break;
        }
        case Kind::Ripple: rippleAt_ = frames_; rippleAtPos_ = app.mouse; break;
        case Kind::Mark: std::cout << "[mark] " << a.s << "  t=" << (double)frames_ / 60.0 << " s (frame " << frames_ << ")\n"; break;
        case Kind::Persist: std::cout << "[mark] END  t=" << (double)frames_ / 60.0 << " s\n"; app.persist(); app.quit(); break;
        default: break;
    }
}

// one decision of the level player per call (animations are waited for, like a person watching them)
void AutoPlayer::levelTick(App& app) {
    Screen* s = app.screen();
    int st = s ? s->autoStatus() : -1;
    if (st == 0 && !s->autoIdle()) return;
    if (st != 0) {                                               // won, lost, or not a level page any more
        if (!shotPrefix_.empty() && st > 0) push(Kind::Shot, 0, 0, 0, 0, 1, 0.f, shotPrefix_ + "_end.png");
        std::cout << "[level] " << (s ? s->autoInfo() : "") << " mistakes=" << made_ << "\n";
        inLevel_ = false;
        wait_ = pace_ * 2;
        return;
    }
    if (++moves_ > maxMoves_) { inLevel_ = false; std::cout << "[level] stopped: " << s->autoInfo() << "\n"; return; }
    if (pend_ != 0) {                                            // the cursor has arrived at the room: click it now
        bool mistake = pend_ == 2;
        pend_ = 0;
        rippleAt_ = frames_;
        rippleAtPos_ = app.mouse;
        if (mistake) {
            if (s->autoMistake()) {
                ++made_;
                if (made_ == 1 && !shotPrefix_.empty()) push(Kind::Shot, 0, 0, 0, 0, 1, 0.f, shotPrefix_ + "_m.png");
                if (!fail_) ++steps_;
                wait_ = pace_;
                return;
            }
            if (fail_) { inLevel_ = false; return; }
        }
        if (!s->autoCorrect()) { wait_ = pace_; if (++steps_ > 4000) inLevel_ = false; return; }
        ++steps_;
        wait_ = pace_;
        return;
    }
    if (hint_ && !hinted_ && steps_ >= 2) { s->autoHint(); hinted_ = true; wait_ = pace_ * 4; return; }
    bool wantMistake = fail_ || (made_ < mistakes_ && steps_ % 2 == 1);
    if (cursor_) {                                               // demo mode: the cursor travels to the room first, then the move happens
        sf::Vector2f p;
        if (s->autoPrepare(wantMistake, p)) {
            glide(app.mouse, (int)p.x, (int)p.y);
            pend_ = wantMistake ? 2 : 1;
            return;
        }
    }
    if (wantMistake) {
        if (s->autoMistake()) {
            ++made_;
            if (made_ == 1 && !shotPrefix_.empty()) push(Kind::Shot, 0, 0, 0, 0, 1, 0.f, shotPrefix_ + "_m.png");
            if (!fail_) ++steps_;
            wait_ = pace_;
            return;
        }
        if (fail_) { inLevel_ = false; return; }
    }
    if (!s->autoCorrect()) { wait_ = pace_; if (++steps_ > 4000) inLevel_ = false; return; }
    ++steps_;
    wait_ = pace_;
}

void AutoPlayer::tick(App& app) {
    ++frames_;
    if (wait_ > 0) { --wait_; return; }
    if (!waitName_.empty()) {                                    // waiting for a page (animations and result pages take a variable time)
        Screen* s = app.screen();
        if ((s && waitName_ == s->pageName()) || --waitMax_ <= 0) waitName_.clear();
        else return;
    }
    if (qi_ < queue_.size()) {
        Act a = queue_[qi_++];
        if (qi_ >= queue_.size()) { queue_.clear(); qi_ = 0; }
        run(app, a);
        wait_ = a.after > 0 ? a.after - 1 : 0;
        return;
    }
    if (inLevel_) { levelTick(app); return; }
    if (pc_ < cmds_.size()) expand(app, cmds_[pc_++]);
}
