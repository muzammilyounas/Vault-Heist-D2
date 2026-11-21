// Temporary typography showcase (open it with F9 on the main menu). It shows the proposed font system at game resolution on the
// real dungeon backdrop, a comparison of every bundled font, and the three effect strengths. Remove it after the fonts are chosen.
#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include "Cartoon.h"
#include <cmath>
#include "Theme.h"
#include "TitleLogo.h"
#include "Typography.h"
#include "Widgets.h"

namespace {

// largest size <= `size` at which `text` still fits `maxW` (never clip or overlap)
unsigned fitSize(const Typography& ty, const sf::Font& f, const std::string& text, float maxW, unsigned size, float spacing = 1.f) {
    while (size > 10 && ty.width(f, text, size, spacing) > maxW) --size;
    return size;
}

class TypographyScreen : public Screen {
public:
    const char* pageName() const override { return "Typography"; }
private:
    int page = 0;                 // 0 proposed system, 1 logo fonts, 2 buttons and HUD fonts, 3 effect strength
    int bg = 1;                   // backdrop: 0 full dungeon, 1 dimmed (as in the menus), 2 dark
    double t = 0;
    TitleLogo logo_;
    Button prev{{}, "< Prev", "prev"}, next{{}, "Next >", "next"}, backBtn{{}, "Back", "back"}, bgBtn{{}, "Backdrop (B)", "bg"};
    static constexpr int kPages = 4;

public:
    explicit TypographyScreen(App& a) : Screen(a) {}
    float backdropDim() const override { return bg == 0 ? 0.f : bg == 1 ? 0.55f : 0.9f; }
    void update(double dt) override { t += dt; }

    void layout() {
        float y = app.size().y - 52.f, cx = app.size().x / 2.f;
        prev.rect = sf::FloatRect(cx - 330.f, y, 120.f, 38.f);
        next.rect = sf::FloatRect(cx - 200.f, y, 120.f, 38.f);
        bgBtn.rect = sf::FloatRect(cx - 70.f, y, 190.f, 38.f);
        backBtn.rect = sf::FloatRect(cx + 130.f, y, 120.f, 38.f);
    }
    void go(int d) { page = (page + d + kPages) % kPages; }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Left) go(-1);
            else if (e.key.code == sf::Keyboard::Right) go(1);
            else if (e.key.code == sf::Keyboard::B) bg = (bg + 1) % 3;
            else if (e.key.code == sf::Keyboard::Escape) app.switchTo(app.makeMenu());
            return;
        }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        if (prev.contains(app.mouse)) go(-1);
        else if (next.contains(app.mouse)) go(1);
        else if (bgBtn.contains(app.mouse)) bg = (bg + 1) % 3;
        else if (backBtn.contains(app.mouse)) app.switchTo(app.makeMenu());
    }

    // ---- small building blocks that mimic the real UI around the lettering --------------------------------------------------
    void pill(sf::RenderWindow& w, sf::FloatRect r, const std::string& label, const sf::Font& f, int strength, bool primary = false) {
        sf::Color ink = Theme::Ink();
        float rad = r.height / 2.f;
        drawRoundRect(w, sf::FloatRect(r.left, r.top + 4.f, r.width, r.height), rad, ink, sf::Color::Transparent);
        drawRoundRect(w, r, rad, primary ? sf::Color(92, 184, 96) : sf::Color(78, 160, 84), ink, 3.f);
        drawRoundRect(w, sf::FloatRect(r.left + rad * 0.6f, r.top + 4.f, r.width - rad * 1.2f, r.height * 0.22f), r.height * 0.11f, sf::Color(255, 255, 255, 60), sf::Color::Transparent);
        TypeStyle st = Typography::style(TypeRole::Button, strength);
        unsigned size = fitSize(app.fonts.type, f, label, r.width - 30.f, (unsigned)(r.height * 0.5f));
        app.fonts.type.draw(w, f, label, sf::Vector2f(r.left + r.width / 2.f, r.top + r.height / 2.f - size * 0.66f), size, st);
    }
    void plaque(sf::RenderWindow& w, sf::FloatRect r, const std::string& label, const sf::Font& f, int strength) {
        sf::Color ink = Theme::Ink();
        drawRoundRect(w, sf::FloatRect(r.left + 3.f, r.top + 4.f, r.width, r.height), 10.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
        drawRoundRect(w, r, 10.f, sf::Color(66, 148, 74), ink, 3.f);
        drawRoundRect(w, sf::FloatRect(r.left + 4.f, r.top + 3.f, r.width - 8.f, r.height * 0.3f), 6.f, sf::Color(255, 255, 255, 40), sf::Color::Transparent);
        TypeStyle st = Typography::style(TypeRole::Hud, strength);
        unsigned size = fitSize(app.fonts.type, f, label, r.width - 24.f, (unsigned)(r.height * 0.62f));
        app.fonts.type.draw(w, f, label, sf::Vector2f(r.left + r.width / 2.f, r.top + r.height / 2.f - size * 0.66f), size, st);
    }
    void burst(sf::RenderWindow& w, sf::Vector2f c, float rx, float ry, sf::Color col) {
        sf::Color ink = Theme::Ink();
        for (int layer = 0; layer < 2; ++layer) {
            float grow = layer == 0 ? 1.06f : 1.f;
            sf::Color fill = layer == 0 ? ink : col;
            for (int s = 0; s < 18; ++s) {
                float a0 = (s * 20.f + (float)t * 6.f) * 3.14159265f / 180.f, am = a0 + 0.17f, a1 = a0 + 0.349f;
                float outer = (s % 2 ? 1.0f : 0.8f) * grow, inner = 0.66f * grow;
                sf::ConvexShape k(3);
                k.setPoint(0, sf::Vector2f(c.x + std::cos(a0) * rx * inner, c.y + std::sin(a0) * ry * inner));
                k.setPoint(1, sf::Vector2f(c.x + std::cos(am) * rx * outer, c.y + std::sin(am) * ry * outer));
                k.setPoint(2, sf::Vector2f(c.x + std::cos(a1) * rx * inner, c.y + std::sin(a1) * ry * inner));
                k.setFillColor(fill);
                w.draw(k);
            }
            sf::CircleShape core(1.f, 40);
            core.setOrigin(1.f, 1.f);
            core.setScale(rx * 0.68f * grow, ry * 0.68f * grow);
            core.setPosition(c);
            core.setFillColor(fill);
            w.draw(core);
        }
    }
    void caption(sf::RenderWindow& w, const std::string& s, float x, float y, bool centered = false) {
        drawInkText(w, app.fonts.regular, s, x, y, 12, sf::Color(230, 214, 190), 2.f, centered);
    }
    void panel(sf::RenderWindow& w, sf::FloatRect r) { drawPanel(w, r, sf::Color(30, 18, 16, 190), Theme::Ink()); }

    // ---- page 0: the proposed system, every text role of the brief in place ---------------------------------------------
    void pageSystem(sf::RenderWindow& w) {
        float cx = app.size().x / 2.f;
        const Typography& ty = app.fonts.type;
        // A. logo + subtitle
        logo_.draw(w, ty.font(TypeRole::Logo), "VAULT HEIST", sf::Vector2f(cx, 96.f), 92, t);
        TypeStyle sub = Typography::style(TypeRole::Heading, 0);
        sub.fill = sf::Color(255, 238, 200);
        sub.spacing = 3.2f;
        ty.draw(w, ty.font(TypeRole::Heading), "THE LIVING VAULT", sf::Vector2f(cx, 150.f), 22, sub);
        caption(w, "A  Logo - Bowlby One SC 92 px (gradient)   |   subtitle - Changa One 22 px, spaced", cx, 184.f, true);
        // B / C. act and level titles
        TypeStyle act = Typography::style(TypeRole::Heading, 1);
        ty.draw(w, ty.font(TypeRole::Heading), "ACT 03 \xE2\x80\x94 THE ARCHITECT'S TEMPLE", sf::Vector2f(cx, 208.f), 34, act);
        TypeStyle lvl = Typography::style(TypeRole::Heading, 1);
        lvl.fill = sf::Color(255, 232, 170);
        ty.draw(w, ty.font(TypeRole::Heading), "LEVEL 12 \xE2\x80\x94 THE FINAL CHALLENGE", sf::Vector2f(cx, 254.f), 28, lvl);
        caption(w, "B  Act title - Changa One 34 px        C  Level title - Changa One 28 px", cx, 292.f, true);
        // D. menu buttons
        panel(w, sf::FloatRect(48.f, 322.f, 356.f, 410.f));
        const char* labels[5] = {"PLAY GAME", "CAMPAIGN", "ENDLESS SURVIVAL", "SANDBOX", "SETTINGS"};
        for (int i = 0; i < 5; ++i) pill(w, sf::FloatRect(72.f, 340.f + i * 64.f, 308.f, 48.f), labels[i], ty.font(TypeRole::Button), 1, i == 0);
        caption(w, "D  Buttons - Lilita One 24 px, cream on green", 72.f, 700.f);
        // E. HUD
        panel(w, sf::FloatRect(430.f, 322.f, 440.f, 200.f));
        const char* hud[4] = {"SCORE: 2500", "COINS: 125", "ALARM: 03/10", "TIME: 00:45"};
        for (int i = 0; i < 4; ++i)
            plaque(w, sf::FloatRect(448.f + (i % 2) * 206.f, 340.f + (i / 2) * 68.f, 192.f, 52.f), hud[i], ty.font(TypeRole::Hud), 1);
        caption(w, "E  HUD - Barlow Condensed ExtraBold 32 px", 448.f, 488.f);
        // F. victory
        panel(w, sf::FloatRect(430.f, 540.f, 440.f, 192.f));
        sf::Vector2f vc(650.f, 636.f);
        burst(w, vc, 200.f, 62.f, sf::Color(206, 92, 48));
        ty.drawGradient(w, ty.font(TypeRole::Victory), "LEVEL COMPLETE!", sf::Vector2f(vc.x, vc.y - 14.f), 40, Typography::style(TypeRole::Victory, 1));
        ty.drawGradient(w, ty.font(TypeRole::Victory), "PERFECT HEIST!", sf::Vector2f(vc.x, vc.y + 36.f), 28, Typography::style(TypeRole::Victory, 1));
        caption(w, "F  Victory - Titan One 40 / 28 px (gradient)", 448.f, 708.f);
        // notes
        panel(w, sf::FloatRect(900.f, 322.f, 410.f, 410.f));
        float y = 338.f;
        drawInkText(w, app.fonts.symbols, "WHAT TO LOOK AT", 920.f, y, 15, Theme::Gold(), 2.f);
        y += 30.f;
        const char* notes[] = {"Warm gold and orange lettering on a dark", "brown outline; only the logo and the victory", "text use a gradient (cached picture).", "",
                               "Depth is subtle: a thin extrusion, a soft", "shadow and a light rim on the top edges.", "", "Press B to change the backdrop and judge",
                               "readability on the busy dungeon.", "", "Right arrow: compare every font and the three", "effect strengths (flat / subtle / strong)."};
        for (const char* n : notes) { drawText(w, app.fonts.regular, n, 920.f, y, 14, sf::Color(240, 228, 208)); y += 21.f; }
    }

    // ---- page 1: the logo in every candidate font ------------------------------------------------------------------------
    void pageLogos(sf::RenderWindow& w) {
        const Typography& ty = app.fonts.type;
        drawInkText(w, app.fonts.symbols, "LOGO  -  \"VAULT HEIST\" IN EVERY BUNDLED FONT  (same subtle style)", 40.f, 18.f, 18, Theme::Gold(), 2.f);
        int order[7] = {TypeFont::BowlbyOneSC, TypeFont::TitanOne, TypeFont::Bungee, TypeFont::BungeeShade, TypeFont::ChangaOne, TypeFont::LilitaOne,
                        TypeFont::BarlowCondensed};
        for (int i = 0; i < 7; ++i) {
            int col = i % 2, row = i / 2;
            sf::FloatRect cell(36.f + col * 656.f, 56.f + row * 168.f, 636.f, 156.f);
            panel(w, cell);
            const sf::Font& f = ty.candidate(order[i]);
            unsigned size = fitSize(ty, f, "VAULT HEIST", cell.width - 70.f, 66);
            logo_.draw(w, f, "VAULT HEIST", sf::Vector2f(cell.left + cell.width / 2.f, cell.top + 70.f), size, t);
            std::string name = Typography::candidateName(order[i]);
            std::string glyphs = std::string("dash ") + (f.hasGlyph(0x2014) ? "ok" : "MISSING") + "   apostrophe " + (f.hasGlyph('\'') ? "ok" : "MISSING") +
                                 "   star " + (f.hasGlyph(0x2605) ? "ok" : "no") + "   digits " + (f.hasGlyph('7') ? "ok" : "MISSING");
            if (!ty.candidateLoaded(order[i])) name += "  (NOT LOADED)";
            drawInkText(w, app.fonts.symbols, name, cell.left + 14.f, cell.top + 124.f - 10.f, 14, Theme::Text(), 2.f);
            drawText(w, app.fonts.regular, glyphs, cell.left + 14.f, cell.top + 124.f + 12.f, 11, sf::Color(214, 200, 180));
        }
    }

    // ---- page 2: buttons and HUD fonts side by side ---------------------------------------------------------------------
    void pageButtonsHud(sf::RenderWindow& w) {
        const Typography& ty = app.fonts.type;
        drawInkText(w, app.fonts.symbols, "BUTTONS  (long label tested: fitted so it never clips)", 40.f, 14.f, 17, Theme::Gold(), 2.f);
        int bf[5] = {TypeFont::LilitaOne, TypeFont::ChangaOne, TypeFont::Bungee, TypeFont::TitanOne, TypeFont::BowlbyOneSC};
        for (int c = 0; c < 5; ++c) {
            sf::FloatRect col(26.f + c * 266.f, 44.f, 254.f, 270.f);
            panel(w, col);
            drawInkText(w, app.fonts.symbols, Typography::candidateName(bf[c]), col.left + 12.f, col.top + 8.f, 14, Theme::Text(), 2.f);
            const char* labels[3] = {"PLAY GAME", "CAMPAIGN", "ENDLESS SURVIVAL"};
            for (int r = 0; r < 3; ++r) pill(w, sf::FloatRect(col.left + 14.f, col.top + 44.f + r * 70.f, 226.f, 50.f), labels[r], ty.candidate(bf[c]), 1, r == 0);
        }
        drawInkText(w, app.fonts.symbols, "HUD  (SCORE / COINS / ALARM / TIME)", 40.f, 336.f, 17, Theme::Gold(), 2.f);
        int hf[5] = {TypeFont::BarlowCondensed, TypeFont::LilitaOne, TypeFont::ChangaOne, TypeFont::Bungee, TypeFont::TitanOne};
        for (int r = 0; r < 5; ++r) {
            float y = 366.f + r * 66.f;
            panel(w, sf::FloatRect(26.f, y, 1308.f, 58.f));
            drawInkText(w, app.fonts.symbols, Typography::candidateName(hf[r]), 40.f, y + 18.f, 14, Theme::Text(), 2.f);
            const char* hud[4] = {"SCORE: 2500", "COINS: 125", "ALARM: 03/10", "TIME: 00:45"};
            for (int i = 0; i < 4; ++i) plaque(w, sf::FloatRect(290.f + i * 258.f, y + 5.f, 244.f, 48.f), hud[i], ty.candidate(hf[r]), 1);
        }
    }

    // ---- page 3: effect strength ----------------------------------------------------------------------------------------
    void pageStrength(sf::RenderWindow& w) {
        const Typography& ty = app.fonts.type;
        drawInkText(w, app.fonts.symbols, "EFFECT STRENGTH  -  same fonts and colours, only the depth changes", 40.f, 14.f, 17, Theme::Gold(), 2.f);
        const char* names[3] = {"0  FLAT  (outline only)", "1  SUBTLE  (recommended)", "2  STRONG  (full 3D)"};
        for (int c = 0; c < 3; ++c) {
            sf::FloatRect col(26.f + c * 439.f, 44.f, 428.f, 660.f);
            panel(w, col);
            float cx = col.left + col.width / 2.f;
            drawInkText(w, app.fonts.symbols, names[c], cx, col.top + 8.f, 16, c == 1 ? Theme::Gold() : Theme::Text(), 2.f, true);
            app.fonts.type.drawGradient(w, ty.font(TypeRole::Logo), "VAULT HEIST", sf::Vector2f(cx, col.top + 86.f), 54, Typography::style(TypeRole::Logo, c));
            TypeStyle heading = Typography::style(TypeRole::Heading, c);
            ty.draw(w, ty.font(TypeRole::Heading), "ACT 03 \xE2\x80\x94 THE ARCHITECT'S TEMPLE", sf::Vector2f(cx, col.top + 150.f), fitSize(ty, ty.font(TypeRole::Heading), "ACT 03 \xE2\x80\x94 THE ARCHITECT'S TEMPLE", col.width - 30.f, 28), heading);
            ty.draw(w, ty.font(TypeRole::Heading), "LEVEL 12 \xE2\x80\x94 THE FINAL CHALLENGE", sf::Vector2f(cx, col.top + 198.f), fitSize(ty, ty.font(TypeRole::Heading), "LEVEL 12 \xE2\x80\x94 THE FINAL CHALLENGE", col.width - 30.f, 24), heading);
            pill(w, sf::FloatRect(col.left + 40.f, col.top + 254.f, col.width - 80.f, 52.f), "PLAY GAME", ty.font(TypeRole::Button), c, true);
            pill(w, sf::FloatRect(col.left + 40.f, col.top + 322.f, col.width - 80.f, 52.f), "ENDLESS SURVIVAL", ty.font(TypeRole::Button), c);
            plaque(w, sf::FloatRect(col.left + 40.f, col.top + 396.f, 164.f, 52.f), "SCORE: 2500", ty.font(TypeRole::Hud), c);
            plaque(w, sf::FloatRect(col.left + col.width - 204.f, col.top + 396.f, 164.f, 52.f), "TIME: 00:45", ty.font(TypeRole::Hud), c);
            burst(w, sf::Vector2f(cx, col.top + 540.f), 170.f, 66.f, sf::Color(206, 92, 48));
            app.fonts.type.drawGradient(w, ty.font(TypeRole::Victory), "LEVEL COMPLETE!", sf::Vector2f(cx, col.top + 528.f), 34, Typography::style(TypeRole::Victory, c));
            app.fonts.type.drawGradient(w, ty.font(TypeRole::Victory), "PERFECT HEIST!", sf::Vector2f(cx, col.top + 580.f), 24, Typography::style(TypeRole::Victory, c));
        }
    }

    void draw(sf::RenderWindow& w) override {
        layout();
        std::string titles[kPages] = {"1/4  PROPOSED SYSTEM", "2/4  LOGO FONTS", "3/4  BUTTON AND HUD FONTS", "4/4  EFFECT STRENGTH"};
        if (page == 0) pageSystem(w);
        else if (page == 1) pageLogos(w);
        else if (page == 2) pageButtonsHud(w);
        else pageStrength(w);
        drawInkText(w, app.fonts.symbols, "TYPOGRAPHY PREVIEW   " + titles[page] + "     (Left/Right = page, B = backdrop, Esc = back)", app.size().x / 2.f, app.size().y - 76.f, 12, sf::Color(230, 216, 190), 2.f, true);
        prev.draw(w, app.fonts, app.mouse);
        next.draw(w, app.fonts, app.mouse);
        bgBtn.draw(w, app.fonts, app.mouse);
        backBtn.draw(w, app.fonts, app.mouse);
    }
};

} // namespace

Box<Screen> App::makeTypography() { return makeBox<TypographyScreen>(*this); }
