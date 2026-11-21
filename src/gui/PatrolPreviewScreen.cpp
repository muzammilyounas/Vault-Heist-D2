// Background gallery (dev page, F10 on the main menu): shows the animated building background of every level.
// Left / Right (or click) = previous / next level of the 20, A = pretend the alarm is nearly full, T = time frozen, Esc = back.
#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include <cmath>
#include "Building.h"
#include "Dungeon.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

class BackgroundGalleryScreen : public Screen {
public:
    const char* pageName() const override { return "BackgroundGallery"; }
private:
public:
    explicit BackgroundGalleryScreen(App& a) : Screen(a) {}
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) app.switchTo(app.makeMenu());
            else if (e.key.code == sf::Keyboard::Right) idx_ = (idx_ + 1) % 20;
            else if (e.key.code == sf::Keyboard::Left) idx_ = (idx_ + 19) % 20;
            else if (e.key.code == sf::Keyboard::A) alert_ = !alert_;
            else if (e.key.code == sf::Keyboard::T) frozen_ = !frozen_;
            else if (e.key.code == sf::Keyboard::G) ghost_ = !ghost_;
            else if (e.key.code == sf::Keyboard::O) outcome_ = (outcome_ + 1) % 3;
        }
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) idx_ = (idx_ + 1) % 20;
    }
    void update(double dt) override { t_ += dt; }
    float backdropDim() const override { return 0.85f; }
    void draw(sf::RenderWindow& w) override {
        int act = 1 + idx_ / 5, lvl = 1 + idx_ % 5;
        std::string id = std::to_string(act) + "." + std::to_string(lvl);
        drawText(w, app.fonts.ui(), "Level " + id + (lvl == 5 ? "   (FINALE)" : "") + "     Left/Right: level   A: alarm  T: freeze  G: ghost  O: won/lost  Esc: back", 680.f, 8.f, 17, Theme::Gold(), true);
        sf::FloatRect r(40.f, 40.f, 1280.f, 730.f);
        drawRoundRect(w, sf::FloatRect(r.left - 4.f, r.top - 4.f, r.width + 8.f, r.height + 8.f), 6.f, sf::Color::Transparent, Theme::Ink(), 4.f);
        BuildingState bs;
        bs.alert = alert_ ? 0.9f : 0.15f;
        bs.frozen = frozen_;
        bs.ghost = ghost_;
        bs.outcome = outcome_;
        bg_.draw(w, r, act, lvl, Dungeon::seedFromId(id), t_, bs);
    }

private:
    double t_ = 0;
    int idx_ = 0;
    bool alert_ = false, frozen_ = false, ghost_ = false;
    int outcome_ = 0;
    BuildingBackground bg_;
};

} // namespace

Box<Screen> App::makePatrolPreview() { return makeBox<BackgroundGalleryScreen>(*this); }
