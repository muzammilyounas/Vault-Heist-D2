// DRAFT logo preview (dev page, F10 on the main menu). Shows the proposed arched lettering on its own, then combined with the
// vault door, coins, treasure bags and a crown. Nothing here is used by the real menu until the design is approved.
#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include "Cartoon.h"
#include <cmath>
#include "Theme.h"
#include "LogoArt.h"
#include "Widgets.h"

namespace {

class LogoPreviewScreen : public Screen {
public:
    const char* pageName() const override { return "LogoPreview"; }
private:
public:
    explicit LogoPreviewScreen(App& a) : Screen(a) {}
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) app.switchTo(app.makeMenu());
    }
    void update(double dt) override { t_ += dt; }
    float backdropDim() const override { return 0.8f; }

    void draw(sf::RenderWindow& w) override {
        drawText(w, app.fonts.regular, "DRAFT 3 - logo preview (F11). Esc = back", 680.f, 10.f, 15, Theme::Dim(), true);
        art_.draw(w, app.fonts, sf::Vector2f(680.f, 440.f), 1.f, t_);
    }

private:
    double t_ = 0;
    LogoArt art_;
};

} // namespace

Box<Screen> App::makeLogoPreview() { return makeBox<LogoPreviewScreen>(*this); }
