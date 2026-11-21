// DEV-ONLY test aid (not part of the game). Uses "#define private public" to reach App internals, so keep it
// out of the submitted game sources. Build + usage: see CLAUDE.md, section "GUI test driver".
// Throwaway GUI test driver (NOT part of the project). Feeds synthetic SFML events into the real
// App/Screen code, mirrors App::run()'s frame loop, saves screenshots, and measures frame cost.
// Usage: driver script.txt     (run with cwd = a scratch folder that has assets/ and levels/)
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <typeinfo>
#include <chrono>
#define private public
#include "gui/App.h"
#include "gui/Theme.h"
#include "gui/Cartoon.h"
#undef private

static sf::Keyboard::Key keyOf(const std::string& n) {
    if (n == "Space") return sf::Keyboard::Space;
    if (n == "Left") return sf::Keyboard::Left;
    if (n == "Right") return sf::Keyboard::Right;
    if (n == "Escape") return sf::Keyboard::Escape;
    if (n == "F9") return sf::Keyboard::F9;
    if (n == "F10") return sf::Keyboard::F10;
    if (n == "F11") return sf::Keyboard::F11;
    if (n == "F1") return sf::Keyboard::F1;
    if (n == "Tab") return sf::Keyboard::Tab;
    if (n == "Enter") return sf::Keyboard::Enter;
    if (n.size() == 1 && n[0] >= 'A' && n[0] <= 'Z') return (sf::Keyboard::Key)(sf::Keyboard::A + (n[0] - 'A'));
    if (n.size() == 1 && n[0] >= '0' && n[0] <= '9') return (sf::Keyboard::Key)(sf::Keyboard::Num0 + (n[0] - '0'));
    return sf::Keyboard::Unknown;
}

struct Driver {
    App app;
    double dt = 1.0 / 60.0;
    void swapIfNext() { if (app.next_) { app.screen_ = mv(app.next_); app.fade_ = 0; } }
    void inject(sf::Event e) {
        app.dispatch(e);
        swapIfNext();
    }
    void frame() { app.frame(dt); }
    void frames(int n) { for (int i = 0; i < n; ++i) frame(); }
    void move(int x, int y) { sf::Event e; e.type = sf::Event::MouseMoved; e.mouseMove.x = x; e.mouseMove.y = y; inject(e); }
    void button(int x, int y, bool down, sf::Mouse::Button b = sf::Mouse::Left) {
        sf::Event e; e.type = down ? sf::Event::MouseButtonPressed : sf::Event::MouseButtonReleased;
        e.mouseButton.button = b; e.mouseButton.x = x; e.mouseButton.y = y; inject(e);
    }
    void click(int x, int y, sf::Mouse::Button b = sf::Mouse::Left) {
        move(x, y); frames(2); button(x, y, true, b); frames(2); button(x, y, false, b); frames(3);
    }
    void drag(int x1, int y1, int x2, int y2, sf::Mouse::Button b = sf::Mouse::Left) {
        move(x1, y1); frames(2); button(x1, y1, true, b); frames(2);
        for (int i = 1; i <= 10; ++i) { move(x1 + (x2 - x1) * i / 10, y1 + (y2 - y1) * i / 10); frames(1); }
        button(x2, y2, false, b); frames(4);
    }
    void key(const std::string& n) {
        sf::Event e; e.type = sf::Event::KeyPressed; e.key.code = keyOf(n);
        e.key.alt = e.key.control = e.key.shift = e.key.system = false; inject(e); frames(3);
        e.type = sf::Event::KeyReleased; inject(e);
    }
    void cmdQ() {      // Cmd+Q as a KeyPressed event with the system modifier
        sf::Event e; e.type = sf::Event::KeyPressed; e.key.code = sf::Keyboard::W;
        e.key.alt = e.key.control = e.key.shift = false; e.key.system = true; inject(e); frames(3);
    }
    void text(const std::string& s) {
        for (char c : s) { sf::Event e; e.type = sf::Event::TextEntered; e.text.unicode = (sf::Uint32)c; inject(e); frames(1); }
    }
    // types a word like a real keyboard: SFML sends KeyPressed and then TextEntered for every letter
    void typekeys(const std::string& s) {
        for (char c : s) {
            char up = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
            sf::Event k; k.type = sf::Event::KeyPressed; k.key.code = keyOf(std::string(1, up));
            k.key.alt = k.key.control = k.key.shift = k.key.system = false; inject(k);
            sf::Event e; e.type = sf::Event::TextEntered; e.text.unicode = (sf::Uint32)c; inject(e);
            frames(2);
        }
    }
    void wheel(int x, int y, float d) {
        sf::Event e; e.type = sf::Event::MouseWheelScrolled; e.mouseWheelScroll.wheel = sf::Mouse::VerticalWheel;
        e.mouseWheelScroll.delta = d; e.mouseWheelScroll.x = x; e.mouseWheelScroll.y = y; inject(e); frames(2);
    }
    void shot(const std::string& file) {
        sf::Texture t; t.create(app.window.getSize().x, app.window.getSize().y); t.update(app.window);
        t.copyToImage().saveToFile(file);
    }
    std::string screenName() { return app.screen_ ? typeid(*app.screen_).name() : "none"; }
};

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: driver script\n"; return 2; }
    try {
        Driver d;
        d.app.introSeen = true;       // scripts start without the story intro (use the `intro` command to turn it back on)
        d.app.window.setFramerateLimit(0);          // run as fast as possible; frame time is measured below
        d.app.screen_ = d.app.makeMenu();
        d.frames(20);
        std::ifstream in(argv[1]);
        std::string line;
        int ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            std::istringstream ss(line);
            std::string c; ss >> c;
            if (c.empty() || c[0] == '#') continue;
            int a = 0, b = 0, x = 0, y = 0; float f = 0; std::string s;
            if (c == "wait") { ss >> a; d.frames(a); }
            else if (c == "click") { ss >> a >> b; d.click(a, b); }
            else if (c == "rclick") { ss >> a >> b; d.click(a, b, sf::Mouse::Right); }
            else if (c == "move") { ss >> a >> b; d.move(a, b); d.frames(2); }
            else if (c == "drag") { ss >> a >> b >> x >> y; d.drag(a, b, x, y); }
            else if (c == "rdrag") { ss >> a >> b >> x >> y; d.drag(a, b, x, y, sf::Mouse::Right); }
            else if (c == "key") { ss >> s; d.key(s); }
            else if (c == "cmdw") { d.cmdQ(); }
            else if (c == "intro") { d.app.introSeen = false; }
            else if (c == "text") { ss >> s; d.text(s); }
            else if (c == "typekeys") { ss >> s; d.typekeys(s); }
            else if (c == "wheel") { ss >> a >> b >> f; d.wheel(a, b, f); }
            else if (c == "shot") { ss >> s; d.shot(s); std::cout << "[shot] " << s << "  screen=" << d.screenName() << "\n"; }
            else if (c == "screen") { std::cout << "[screen] line " << ln << ": " << d.screenName() << "\n"; }
            else if (c == "fps") {      // average cost of a full update+draw+display frame
                ss >> a;
                auto t0 = std::chrono::steady_clock::now();
                d.frames(a);
                double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / a;
                std::cout << "[fps] line " << ln << ": " << ms << " ms/frame (" << 1000.0 / ms << " fps cap)\n";
            }
            else if (c == "size") { std::cout << "[size] window " << d.app.window.getSize().x << "x" << d.app.window.getSize().y << "\n"; }
            else if (c == "quit") break;
            else std::cout << "[?] line " << ln << ": unknown command " << c << "\n";
        }
        d.app.persist();
        d.app.window.close();
    } catch (const std::exception& e) {
        std::cerr << "driver exception: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
