#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include <fstream>
#include "Theme.h"
#include "Cartoon.h"
#include "UiKit.h"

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
    assetDir = assets;
    if (!fonts.load(assets)) loadError = "Could not load fonts from " + assets + "/ (DejaVuSans.ttf)";
    std::string err;
    if (!levels.loadFolder(findDir("levels", "act1.json"), err)) loadError += (loadError.empty() ? "" : "\n") + err;
    save.load();
    leaderboard.load();
    sound.start(assetDir);
}

void App::enter(Box<Screen> target) {
    if (introSeen) { switchTo(mv(target)); return; }
    introSeen = true;
    switchTo(makeIntro(mv(target)));
}

bool App::unlocked(const std::string& id) const {
    if (cheatOpenAll_ || save.owns(ShopItem::MasterKey)) return true;    // session cheat, or the Master Key bought in the shop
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

void App::dispatch(const sf::Event& e) {
    if (e.type == sf::Event::MouseMoved)
        mouse = window.mapPixelToCoords(sf::Vector2i(e.mouseMove.x, e.mouseMove.y), uiView_);
    if (e.type == sf::Event::MouseButtonPressed || e.type == sf::Event::MouseButtonReleased)
        mouse = window.mapPixelToCoords(sf::Vector2i(e.mouseButton.x, e.mouseButton.y), uiView_);
    if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::F1 || e.key.code == sf::Keyboard::Tilde || e.key.code == sf::Keyboard::Tab)) {
        toggleCheatList();
        return;
    }
    if (cheatList_) {                                   // the list swallows input; Esc, Enter or a click closes it
        if ((e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Return)) ||
            e.type == sf::Event::MouseButtonPressed)
            cheatList_ = false;
        return;
    }
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F2) { sound.toggleMute(); showToast(CheatCode::OpenAll, sound.muted() ? "SOUND OFF" : "SOUND ON", "F2 switches it", sound.muted()); return; }
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && !screen_->ownsClickSound()) sound.play(Sfx::Click);
    if (e.type == sf::Event::TextEntered) onTextEntered(e.text.unicode);
    screen_->handle(e);
}

void App::sfxEvent(int type) {
    if (time_ - lastEventSfx_ < 0.07) return;       // never a machine-gun of ticks
    int id = -1;
    switch (type) {
        case EventType::VISIT: case EventType::COMPARE: case EventType::MARK_SORTED: id = Sfx::Tick; break;
        case EventType::INSERT: case EventType::UNLINK: case EventType::EXTRACT_MAX: id = Sfx::Pop; break;
        case EventType::SWAP_VALUE: case EventType::SWAP_CHILDREN: case EventType::HEAP_SWAP: id = Sfx::Swap; break;
        case EventType::ROTATE: id = Sfx::Rotate; break;
        case EventType::BALANCE_ALERT: id = Sfx::Warn; break;
        default: break;
    }
    if (id < 0) return;
    lastEventSfx_ = time_;
    sound.play(id);
}

void App::animSound(const AnimationController& a, size_t& lastIdx) {
    if (!a.active() || a.finished()) { lastIdx = (size_t)-1; return; }
    if (a.index() == lastIdx) return;
    lastIdx = a.index();
    if (a.current().hasEvent) sfxEvent(a.current().ev.type);
}

void App::lockWindowForDemo() {
    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    window.create(sf::VideoMode(1360, 805), "Vault Heist: The Living Vault (auto-play)", sf::Style::Titlebar | sf::Style::Close, cs);
    window.setPosition(sf::Vector2i(55, 40));       // always the same place, so a screen recorder can be set up for exactly this rectangle
    window.setFramerateLimit(60);
    uiView_ = window.getDefaultView();
}

void App::toggleCheatList() {
    cheatList_ = !cheatList_;
    sound.play(Sfx::Whoosh);
    cheatListAge_ = 0;
}

int App::run() {
    screen_ = makeMenu();
    sf::Clock clock;
    while (window.isOpen() && !quit_) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) {
                quit_ = true;
                break;
            }
            if (e.type == sf::Event::Resized) {
                uiView_ = sf::View(sf::FloatRect(0.f, 0.f, (float)e.size.width, (float)e.size.height));
            }
            if (autoplaying_) continue;           // demo mode: the real mouse and keyboard are ignored so they cannot disturb the script
            dispatch(e);
            if (next_) break;
        }
        if (autoplaying_) { autoplayer_.tick(*this); if (autoplayer_.done()) quit_ = true; }
        double dt = clock.restart().asSeconds();
        if (dt > 0.1) dt = 0.1;
        if (fixedStep_) dt = 1.0 / 60.0;
        frame(dt);
    }
    persist();
    leaderboard.save();
    window.close();
    return 0;
}

namespace {
// banner colour of each cheat (a function, not a global table)
sf::Color cheatColor(int k) {
    switch (k) {
        case CheatCode::Ghost: return sf::Color(110, 170, 255);
        case CheatCode::Master: return sf::Color(240, 176, 40);
        case CheatCode::Eye: return sf::Color(196, 92, 220);
        case CheatCode::Freeze: return sf::Color(80, 200, 236);
        default: return sf::Color(60, 160, 70);
    }
}
} // namespace

// Cheat codes (see game/Cheats.h) are typed, case-insensitive, on the menu, the campaign map or during a level.
void App::onTextEntered(sf::Uint32 unicode) {
    if (!screen_ || !screen_->allowsCheatTyping()) { cheatBuf_.clear(); return; }
    if (unicode >= 'a' && unicode <= 'z') unicode -= 32;
    if (unicode < 'A' || unicode > 'Z') { cheatBuf_.clear(); return; }
    cheatBuf_ += (char)unicode;
    if (cheatBuf_.size() > 16) cheatBuf_.erase(0, cheatBuf_.size() - 16);
    for (int k = 0; k < CheatCode::Count; ++k) {
        std::string code = CheatInfo::code(k);
        if (cheatBuf_.size() >= code.size() && cheatBuf_.compare(cheatBuf_.size() - code.size(), code.size(), code) == 0) {
            cheatBuf_.clear();
            runCheat(k);
            return;
        }
    }
}

// SFML sends KeyPressed before TextEntered, so while "GHOSTMODE" or "TIMEFREEZE" is being typed the H, F and Z keys
// would also fire the level's hint / fit / undo hotkeys. A page asks this first and skips its hotkey when it returns true.
bool App::cheatSwallowsKey(sf::Keyboard::Key key) const {
    if (!screen_ || !screen_->allowsCheatTyping()) return false;
    if (key < sf::Keyboard::A || key > sf::Keyboard::Z) return false;
    std::string typed = cheatBuf_ + (char)('A' + (key - sf::Keyboard::A));
    for (int k = 0; k < CheatCode::Count; ++k) {
        std::string code = CheatInfo::code(k);
        for (size_t n = 2; n < code.size() && n <= typed.size(); ++n)          // a suffix of what was typed is a prefix of a code
            if (typed.compare(typed.size() - n, n, code, 0, n) == 0) return true;
    }
    return false;
}

void App::showToast(int kind, const std::string& title, const std::string& sub, bool warning) {
    toastKind_ = kind;
    toastTitle_ = title;
    toastSub_ = sub;
    toastWarn_ = warning;
    toastLen_ = warning ? 2.2 : 3.0;
    toastLeft_ = toastLen_;
    sound.play(warning ? Sfx::Error : Sfx::Cheat);
}

void App::runCheat(int k) {
    std::string name = CheatInfo::code(k);
    if (k == CheatCode::OpenAll) {                       // unlocks the map for this session (never writes the save file)
        cheatOpenAll_ = true;
        cheatUsed_ = true;
        showToast(k, CheatInfo::title(k), CheatInfo::subtitle(k));
        return;
    }
    if (cheatCool_[k] > CheatInfo::kCooldown) {          // still inside its 30 s of effect
        showToast(k, name + " is already active", std::to_string((int)std::ceil(cheatCool_[k] - CheatInfo::kCooldown)) + " s left", true);
        return;
    }
    if (cheatCool_[k] > 0.0) {                           // temporary cheats have a cooldown after use
        showToast(k, name + " is cooling down", "ready again in " + std::to_string((int)std::ceil(cheatCool_[k])) + " s", true);
        return;
    }
    if (!screen_->applyCheat(k)) {                       // in-level cheats need a level that is being played
        showToast(k, name, "only works while playing a level", true);
        return;
    }
    cheatUsed_ = true;
    if (CheatInfo::temporary(k)) cheatCool_[k] = CheatInfo::kDuration + CheatInfo::kCooldown;
    showToast(k, CheatInfo::title(k), CheatInfo::subtitle(k));
    if (k == CheatCode::Freeze) sound.play(Sfx::Freeze);
    else if (k == CheatCode::Ghost) sound.play(Sfx::Ghost);
}

// One update + draw + display. run() calls it every loop; the GUI test driver calls it as well.
void App::frame(double dt) {
    sound.beginFrame();                          // the siren plays only while a page asks for it every frame
    if (next_) { screen_ = mv(next_); fade_ = 0; return; }
    if (!cheatList_) screen_->update(dt);          // the cheat list pauses the page (level timers, animations of the screen)
    if (next_) { screen_ = mv(next_); fade_ = 0; return; }
    time_ += dt;
    for (int k = 0; k < CheatCode::Count; ++k)
        if (cheatCool_[k] > 0.0) cheatCool_[k] -= dt;
    window.clear(Theme::Background());
    window.setView(uiView_);
    cutaway.draw(window, size(), time_, save.outfit(), save.torch());
    if (screen_->backdropDim() > 0.f) {
        sf::RectangleShape dim(size());
        dim.setFillColor(sf::Color(10, 4, 4, (sf::Uint8)(255.f * screen_->backdropDim())));
        window.draw(dim);
    }
    screen_->draw(window);
    window.setView(uiView_);
    if (cheatUsed_) {                          // persistent indicator once any cheat was used this session
        Ui::plaque(window, fonts, screen_->cheatBadgeRect(size()), "CHEAT USED", UiIcon::Siren, time_);
    }
    if (cheatList_) drawCheatList(dt);
    if (toastLeft_ > 0.0) {                    // activation banner with effect-specific particles
        toastLeft_ -= dt;
        float age = (float)(toastLen_ - toastLeft_);
        float fade = toastLeft_ < 0.5 ? (float)(toastLeft_ / 0.5) : 1.f;
        sf::Vector2f c(size().x / 2.f, size().y * 0.42f);
        sf::Color col = toastWarn_ ? sf::Color(200, 90, 60) : cheatColor(toastKind_);
        Ui::burstTitle(window, fonts, c, toastTitle_, 30, Theme::Text(), col, age, time_);
        drawInkText(window, fonts.ui(), toastSub_, c.x, c.y + 54.f, 16, withAlpha(toastWarn_ ? Theme::Error() : Theme::Gold(), fade), 2.5f, true);
        if (!toastWarn_)
            for (int k = 0; k < 16; ++k) {
                float ph = (float)std::fmod(time_ * 0.9 + hash01(k) * 3.0, 1.0);
                sf::Vector2f p(c.x + (hash01(k + 40) - 0.5f) * 560.f, c.y + ph * 170.f);
                if (toastKind_ == CheatCode::Freeze) {            // falling snow
                    sf::CircleShape flake(2.5f + 2.f * hash01(k + 9), 8);
                    flake.setOrigin(flake.getRadius(), flake.getRadius());
                    flake.setPosition(p);
                    flake.setFillColor(sf::Color(235, 248, 255, (sf::Uint8)(230 * fade * (1.f - ph))));
                    window.draw(flake);
                } else if (toastKind_ == CheatCode::Ghost) {      // pale wisps rising
                    sf::CircleShape wisp(4.f + 4.f * hash01(k + 9), 12);
                    wisp.setOrigin(wisp.getRadius(), wisp.getRadius());
                    wisp.setPosition(p.x, c.y + 120.f - ph * 170.f);
                    wisp.setFillColor(sf::Color(200, 225, 255, (sf::Uint8)(150 * fade * (1.f - ph))));
                    window.draw(wisp);
                } else if (toastKind_ == CheatCode::Eye) {        // sparkles
                    Cartoon::spiky(window, p, 6.f + 4.f * hash01(k + 5), 1.6f, 4, withAlpha(sf::Color(255, 220, 255), fade * (1.f - ph)), (float)(time_ * 90.0 + k * 30));
                } else {                                          // coins
                    Cartoon::coin(window, fonts.ui(), p, 9.f, (float)(time_ * 6.0 + k), fade * (1.f - ph));
                }
            }
    }
    if (!loadError.empty()) {
        drawPanel(window, sf::FloatRect(20, size().y - 90, size().x - 40, 70), sf::Color(80, 20, 20), Theme::Error());
        drawWrapped(window, fonts.regular, "Setup problem: " + loadError, 30, size().y - 82, 14, Theme::Text(), size().x - 60);
    }
    fade_ += dt;
    if (fade_ < 0.5) {                         // vault-door iris opens after every screen change
        float k = clamp01((float)(fade_ / 0.5));
        Ui::iris(window, size(), 1.f - (1.f - k) * (1.f - k));
    }
    if (autoplaying_) { window.setView(uiView_); autoplayer_.drawOverlay(window, mouse); }     // demo mode: a visible mouse cursor and click ripples
    window.display();
    sound.endFrame();
}


// Animated cheat-code list (Cmd+Q / F1): one card per code, sliding in one after the other, with how to activate it and its effect.
void App::drawCheatList(double dt) {
    cheatListAge_ += dt;
    float age = (float)cheatListAge_;
    sf::Vector2f sz = size();
    sf::RectangleShape dim(sz);
    dim.setFillColor(sf::Color(8, 3, 4, (sf::Uint8)(215.f * clamp01(age / 0.25f))));
    window.draw(dim);
    // drifting gold sparks
    for (int i = 0; i < 26; ++i) {
        float sp = 0.25f + 0.5f * hash01(i * 7 + 1);
        float y = sz.y - std::fmod(age * 40.f * sp + hash01(i * 3) * sz.y, sz.y);
        float x = hash01(i * 5 + 2) * sz.x + 10.f * std::sin(age * 1.3f + (float)i);
        sf::CircleShape c(1.5f + 2.f * hash01(i + 9));
        c.setPosition(x, y);
        c.setFillColor(sf::Color(255, 200, 61, (sf::Uint8)(40 + 80 * hash01(i + 3))));
        window.draw(c);
    }
    float cx = sz.x / 2.f;
    Ui::burstTitle(window, fonts, sf::Vector2f(cx, 92.f), "CHEAT CODES", 48, Theme::Text(), sf::Color(206, 92, 48), cheatListAge_, time_);
    drawText(window, fonts.regular, "Type a code on the keyboard (no text box needed). In-level cheats limit the level to 1 star and no best score.",
             cx, 138.f, 14, Theme::Dim(), true);
    const int icons[5] = {UiIcon::Lock, UiIcon::Ghost, UiIcon::Key, UiIcon::Eye, UiIcon::Clock};
    float cardW = sz.x - 160.f < 980.f ? sz.x - 160.f : 980.f, cardH = 96.f, gap = 12.f;
    float top = 176.f;
    for (int k = 0; k < CheatCode::Count; ++k) {
        float local = clamp01((age - 0.15f - 0.12f * (float)k) / 0.4f);
        if (local <= 0.f) continue;
        float slide = (1.f - easeOutBack(local)) * 160.f * (k % 2 == 0 ? -1.f : 1.f);
        float x = cx - cardW / 2.f + slide, y = top + (float)k * (cardH + gap);
        sf::FloatRect r(x, y, cardW, cardH);
        sf::Color col = cheatColor(k);
        drawGlow(window, r, 14.f, col, 0.18f + 0.1f * (float)std::sin(time_ * 2.0 + k));
        drawRoundRect(window, r, 14.f, sf::Color(52, 30, 32, (sf::Uint8)(240.f * local)), Theme::Ink(), 3.f);
        sf::RectangleShape stripe(sf::Vector2f(8.f, cardH - 20.f));
        stripe.setPosition(x + 10.f, y + 10.f);
        stripe.setFillColor(col);
        window.draw(stripe);
        Ui::badge(window, sf::Vector2f(x + 62.f, y + cardH / 2.f), 30.f, icons[k], time_, true);
        drawRole(window, fonts, TypeRole::Hud, CheatInfo::code(k), x + 112.f, y + 8.f, 34, false, Theme::Gold());
        drawText(window, fonts.regular, CheatInfo::where(k), x + 112.f, y + 48.f, 14, col, false);
        drawWrapped(window, fonts.regular, CheatInfo::effect(k), x + 112.f, y + 68.f, 13, Theme::Text(), cardW - 130.f, 2.f);
        if (CheatInfo::temporary(k))
            drawText(window, fonts.regular, "30 s", x + cardW - 20.f - textWidth(fonts.regular, "30 s", 16), y + 12.f, 16, Theme::Gold(), false);
    }
    float pulse = 0.6f + 0.4f * (float)std::sin(time_ * 3.0);
    drawText(window, fonts.regular, "Esc / Enter / click, or F1 / Tab / ~ again, closes this list    -    F2: sound on / off", cx, sz.y - 34.f, 15,
             withAlpha(Theme::Dim(), pulse), true);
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
    if (z > kMaxZoom) z = kMaxZoom;
    zoom = z;
    manual = false;
    view.setSize(area.width * zoom, area.height * zoom);
    view.setCenter((x0 + x1) / 2.f, (y0 + y1) / 2.f + 10.f);
}

void Canvas::zoomAt(sf::RenderWindow& w, sf::Vector2i pixel, float factor) {
    sf::Vector2f before = w.mapPixelToCoords(pixel, view);
    float nz = zoom * factor;
    // Block only moves that go FURTHER outside the allowed range (a graph can be fitted outside it; a plain range check would then refuse
    // zooming back in as well).
    if (factor > 1.f && nz > kMaxZoom) return;
    if (factor < 1.f && nz < kMinZoom) return;
    zoom = nz;
    view.zoom(factor);
    sf::Vector2f after = w.mapPixelToCoords(pixel, view);
    view.move(before - after);
}

void Canvas::wheel(sf::RenderWindow& w, sf::Vector2i pixel, float delta) {
    if (delta > -0.01f && delta < 0.01f) return;      // trackpads send zero / tiny deltas while scrolling coasts: never zoom on those
    if (delta > 3.f) delta = 3.f;
    if (delta < -3.f) delta = -3.f;
    manual = true;
    zoomAt(w, pixel, std::pow(0.9f, delta));
}

void Canvas::follow(const List<NodePos>& pos, double dt) {
    if (pos.empty() || area.width < 20.f || area.height < 20.f) return;
    float x0, y0, x1, y1;
    LayoutEngine::bounds(pos, x0, y0, x1, y1);
    float gw = x1 - x0, gh = y1 - y0;
    int n = (int)pos.size();
    if (n != sigN || std::fabs(gw - sigW) > 1.5f || std::fabs(gh - sigH) > 1.5f) {      // the graph changed: fit again
        sigN = n; sigW = gw; sigH = gh;
        manual = false;
    }
    const float margin = 70.f;
    sf::Vector2f c = view.getCenter();
    if (!manual) {
        float tz = maxOf((gw + 2 * margin) / area.width, (gh + 2 * margin) / area.height);
        if (tz < 0.55f) tz = 0.55f;                    // small graphs are shown big, but never more than ~1.8x
        if (tz > kMaxZoom) tz = kMaxZoom;
        sf::Vector2f tc((x0 + x1) / 2.f, (y0 + y1) / 2.f + 10.f);
        if (zoom < tz - 0.001f) { zoom = tz; c = tc; }                 // graph too big for the picture: zoom out immediately
        else {
            float k = (float)(1.0 - std::exp(-dt * 9.0));              // otherwise ease towards the best fit
            if (k > 1.f) k = 1.f;
            zoom += (tz - zoom) * k;
            c += (tc - c) * k;
        }
    } else {
        // Manual mode. When the view is big enough to hold the whole graph (zoomed out) the graph is kept fully inside it, whatever the
        // pointer position of the last zoom was. When zoomed in, the player may pan around, but never so far that the graph is lost.
        const float pad = 46.f;
        float vw = zoom * area.width, vh = zoom * area.height;
        auto clampAxis = [&](float& cc, float g0, float g1, float v) {
            if (v >= (g1 - g0) + 2.f * pad) {
                float lo = g1 + pad - v / 2.f, hi = g0 - pad + v / 2.f;      // graph fully inside the view
                if (cc < lo) cc = lo;
                if (cc > hi) cc = hi;
            } else {
                float lo = g0 - v * 0.42f, hi = g1 + v * 0.42f;              // zoomed in: keep some of the graph in view
                if (cc < lo) cc = lo;
                if (cc > hi) cc = hi;
            }
        };
        clampAxis(c.x, x0, x1, vw);
        clampAxis(c.y, y0, y1, vh);
    }
    view.setSize(area.width * zoom, area.height * zoom);
    view.setCenter(c);
}

bool Canvas::graphInside(const List<NodePos>& pos, float labelPad) const {
    if (pos.empty()) return true;
    float x0, y0, x1, y1;
    LayoutEngine::bounds(pos, x0, y0, x1, y1);
    sf::Vector2f c = view.getCenter(), s = view.getSize();
    float pad = labelPad;
    return x0 - pad >= c.x - s.x / 2.f - 1.f && x1 + pad <= c.x + s.x / 2.f + 1.f && y0 - pad >= c.y - s.y / 2.f - 1.f && y1 + pad <= c.y + s.y / 2.f + 1.f;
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
    drawText(t, f.ui(), "EVENT LOG", r.left + 10, r.top + 6, 13, Theme::Gold());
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
