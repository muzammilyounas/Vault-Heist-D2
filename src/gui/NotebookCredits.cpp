#include <cmath>
#include "App.h"
#include "Cartoon.h"
#include "BobArt.h"
#include "Characters.h"
#include "Theme.h"
#include "UiKit.h"

// ---------------------------------------------------------------------------------------------------------------------------------------
// Bob's Notebook (one spread per mission: a doodle of your own answer on the left page, the algorithm, its rule and its cost on the right, index tabs on the edge)
// and the scrolling credits after the finale.
// The text comes from levels/story.json through the StoryManager; this file only draws it.
// ---------------------------------------------------------------------------------------------------------------------------------------
namespace {
bool hasLower(const std::string& s) { for (size_t i = 0; i < s.size(); ++i) if (s[i] >= 'a' && s[i] <= 'z') return true; return false; }
sf::Color mixc2(sf::Color a, sf::Color b, float k) { return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * k), (sf::Uint8)(a.g + (b.g - a.g) * k), (sf::Uint8)(a.b + (b.b - a.b) * k)); }

// the doodle: the mission played to its solution, redrawn small.  The streets of the answer are drawn with a red pen, one after another (`ink01` = how far the pen got).
void doodle(sf::RenderTarget& w, const Fonts& f, const Level& lv, sf::FloatRect r, float ink01) {
    const Graph& g = lv.graph();
    float s = (r.width / 1000.f < r.height / 600.f ? r.width / 1000.f : r.height / 600.f) * 0.86f;
    sf::Vector2f o(r.left + (r.width - 1000.f * s) / 2.f, r.top + (r.height - 600.f * s) / 2.f);
    auto pos = [&](int v) { return sf::Vector2f(o.x + g.vertex(v).x * s, o.y + g.vertex(v).y * s); };
    int inkedCount = 0;
    for (int e = 0; e < g.edgeCount(); ++e) { int m = lv.edgeMark(e); if (m == Mark::Accepted || m == Mark::Current || m == Mark::Selected) ++inkedCount; }
    float pen = ink01 * (float)(inkedCount + 1);
    int j = 0;
    for (int e = 0; e < g.edgeCount(); ++e) {                                              // pencil lines first, the red pen on top
        sf::Vector2f a = pos(g.edge(e).from), b = pos(g.edge(e).to), d = b - a;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 1.f) continue;
        int m = lv.edgeMark(e);
        bool inked = m == Mark::Accepted || m == Mark::Current || m == Mark::Selected;
        sf::Vector2f n(-d.y / len, d.x / len);
        sf::Vector2f mid = (a + b) / 2.f + n * (2.5f * (float)std::sin(e * 2.3));          // a slightly bent, hand-drawn line
        sf::Color pc(150, 160, 200);
        sf::VertexArray pencil(sf::LineStrip, 3);
        pencil[0] = sf::Vertex(a, pc); pencil[1] = sf::Vertex(mid, pc); pencil[2] = sf::Vertex(b, pc);
        w.draw(pencil);
        if (!inked) continue;
        float frac = clamp01(pen - (float)j);
        ++j;
        if (frac <= 0.f) continue;
        sf::Color rc(200, 52, 60);
        for (int k = -1; k <= 1; ++k) {
            sf::VertexArray v2(sf::LineStrip, 3);
            sf::Vector2f b2 = a + (b - a) * frac, m2 = a + (mid - a) * frac;
            v2[0] = sf::Vertex(a + n * (float)k, rc); v2[1] = sf::Vertex(m2 + n * (float)k, rc); v2[2] = sf::Vertex(b2 + n * (float)k, rc);
            w.draw(v2);
        }
    }
    for (int v = 0; v < g.vertexCount(); ++v) {
        sf::Vector2f c = pos(v);
        int m = lv.vertexMark(v);
        bool inked = m == Mark::Accepted || m == Mark::Visited || m == Mark::Current;
        sf::CircleShape ring(11.f, 20);
        ring.setOrigin(11.f, 11.f);
        ring.setPosition(c);
        ring.setFillColor(inked ? sf::Color(255, 236, 170) : sf::Color(250, 246, 232));
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(sf::Color(46, 40, 92));
        w.draw(ring);
        drawText(w, f.symbols, g.label(v), c.x, c.y - 9.f, 14, sf::Color(46, 40, 92), true);
    }
}

// a strip of washi tape across a corner
void tape(sf::RenderTarget& w, sf::Vector2f c, float rot) {
    sf::RectangleShape t(sf::Vector2f(64.f, 22.f));
    t.setOrigin(32.f, 11.f);
    t.setPosition(c);
    t.setRotation(rot);
    t.setFillColor(sf::Color(255, 224, 130, 190));
    t.setOutlineThickness(1.f);
    t.setOutlineColor(sf::Color(200, 170, 80, 160));
    w.draw(t);
}
}  // namespace

void App::drawNotebook(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const double t = screenAge_;
    const List<LevelDef>& camp = levels_.campaign();
    if (nbSel_ < 0 || nbSel_ >= (int)camp.size()) nbSel_ = 0;
    const LevelDef& d = camp[(size_t)nbSel_];
    const MissionStory* ms = story_.mission(d.id);
    const bool written = save_.stars(d.id) > 0;
    // ---- the desk: night, a warm lamp in the corner, planks, a pencil ----
    sf::RectangleShape bg(sf::Vector2f(W, H));
    bg.setFillColor(sf::Color(22, 18, 46));
    win_.draw(bg);
    for (int i = 0; i < 26; ++i) { sf::RectangleShape pl(sf::Vector2f(W, 2.f)); pl.setPosition(0.f, (float)i * 32.f); pl.setFillColor(sf::Color(30, 24, 58)); win_.draw(pl); }
    drawGlow(win_, sf::FloatRect(W - 360.f, -80.f, 480.f, 360.f), 200.f, sf::Color(255, 190, 90), 0.22f + 0.04f * (float)std::sin(t * 1.5));
    {
        sf::RectangleShape pencil(sf::Vector2f(220.f, 12.f));
        pencil.setOrigin(0.f, 6.f);
        pencil.setPosition(1010.f, 738.f);
        pencil.setRotation(-4.f);
        pencil.setFillColor(sf::Color(240, 190, 60));
        pencil.setOutlineThickness(2.f);
        pencil.setOutlineColor(Theme::Ink());
        win_.draw(pencil);
        sf::ConvexShape tip(3);
        tip.setPoint(0, sf::Vector2f(1010.f, 732.f)); tip.setPoint(1, sf::Vector2f(1010.f, 744.f)); tip.setPoint(2, sf::Vector2f(984.f, 739.f));
        tip.setFillColor(sf::Color(236, 206, 160));
        tip.setOutlineThickness(2.f);
        tip.setOutlineColor(Theme::Ink());
        win_.draw(tip);
        sf::RectangleShape rub(sf::Vector2f(24.f, 12.f));
        rub.setPosition(1228.f, 731.f);
        rub.setFillColor(sf::Color(236, 130, 140));
        rub.setOutlineThickness(2.f);
        rub.setOutlineColor(Theme::Ink());
        win_.draw(rub);
    }
    // ---- the answer, played to its solution once per page (cached) ----
    if (written && nbLevelId_ != d.id) {
        nbLevel_ = levels_.create(d.id);
        nbLevelId_ = d.id;
        if (nbLevel_) for (int i = 0; i < 4000 && nbLevel_->status == LevelStatus::Playing; ++i) if (!nbLevel_->autoPlay()) break;
    }
    // ---- the book: a navy cover with a gold edge, two cream pages, the rings, a bookmark ribbon ----
    sf::FloatRect book(40.f, 70.f, 1200.f, 630.f);
    drawRoundRect(win_, sf::FloatRect(book.left + 8.f, book.top + 12.f, book.width, book.height), 18.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
    drawRoundRect(win_, book, 18.f, sf::Color(34, 36, 96), Theme::Ink(), 5.f);
    drawRoundRect(win_, sf::FloatRect(book.left + 7.f, book.top + 7.f, book.width - 14.f, book.height - 14.f), 14.f, sf::Color::Transparent, sf::Color(200, 160, 60), 2.f);
    sf::FloatRect lp(56.f, 86.f, 560.f, 598.f), rp(cx + 14.f, 86.f, 520.f, 598.f);
    drawRoundRect(win_, lp, 8.f, sf::Color(244, 236, 214), sf::Color(120, 100, 80), 2.f);
    drawRoundRect(win_, rp, 8.f, sf::Color(244, 236, 214), sf::Color(120, 100, 80), 2.f);
    for (int i = 0; i < 9; ++i) { sf::CircleShape ring(9.f, 20); ring.setOrigin(9.f, 9.f); ring.setPosition(cx, 120.f + (float)i * 64.f); ring.setFillColor(sf::Color(190, 194, 214)); ring.setOutlineThickness(3.f); ring.setOutlineColor(Theme::Ink()); win_.draw(ring); }
    drawRole(win_, fonts_, TypeRole::Heading, "BOB'S NOTEBOOK", cx, 12.f, 44);
    drawText(win_, fonts_.regular, std::to_string(nbSel_ * 2 + 1), lp.left + lp.width / 2.f, lp.top + lp.height - 24.f, 13, sf::Color(150, 140, 150), true);      // page numbers
    drawText(win_, fonts_.regular, std::to_string(nbSel_ * 2 + 2), rp.left + rp.width / 2.f, rp.top + rp.height - 24.f, 13, sf::Color(150, 140, 150), true);
    // ---- the left page: the title, the doodle of the answer taped in, the stars ----
    {
        float k = easeOutBack(clamp01((float)((nbTurn_ - 0.1) / 0.4)));
        drawText(win_, fonts_.ui(), "MISSION " + d.id, lp.left + 36.f, lp.top + 16.f, 18, sf::Color(130, 120, 140));
        drawText(win_, fonts_.ui(), written ? d.title : "???", lp.left + 36.f, lp.top + 40.f, 42, written ? sf::Color(190, 52, 60) : sf::Color(150, 142, 160));
        sf::FloatRect pic(lp.left + 36.f, lp.top + 112.f, lp.width - 72.f, 340.f);
        sf::Transform tr;
        tr.translate(pic.left + pic.width / 2.f, pic.top + pic.height / 2.f).rotate(-1.2f * (1.f - k) - 0.6f).scale(0.8f + 0.2f * k, 0.8f + 0.2f * k).translate(-pic.width / 2.f, -pic.height / 2.f);
        sf::RenderStates rs(tr);
        sf::RectangleShape shadow(sf::Vector2f(pic.width, pic.height));
        shadow.setPosition(6.f, 8.f);
        shadow.setFillColor(sf::Color(0, 0, 0, 40));
        win_.draw(shadow, rs);
        sf::RectangleShape card(sf::Vector2f(pic.width, pic.height));
        card.setFillColor(sf::Color(252, 248, 236));
        card.setOutlineThickness(2.f);
        card.setOutlineColor(sf::Color(110, 100, 130));
        win_.draw(card, rs);
        for (float gy = 22.f; gy < pic.height; gy += 22.f) { sf::RectangleShape gl(sf::Vector2f(pic.width, 1.f)); gl.setPosition(0.f, gy); gl.setFillColor(sf::Color(200, 210, 230, 110)); win_.draw(gl, rs); }       // squared paper
        for (float gx = 22.f; gx < pic.width; gx += 22.f) { sf::RectangleShape gl(sf::Vector2f(1.f, pic.height)); gl.setPosition(gx, 0.f); gl.setFillColor(sf::Color(200, 210, 230, 110)); win_.draw(gl, rs); }
        if (k > 0.5f) {
            if (written && nbLevel_) doodle(win_, fonts_, *nbLevel_, pic, clamp01((float)((nbTurn_ - 0.4) / 1.2)));
            else { Ui::padlock(win_, sf::Vector2f(pic.left + pic.width / 2.f, pic.top + pic.height / 2.f - 10.f), 1.6f, 0.f, true); drawText(win_, fonts_.ui(), "Locked", pic.left + pic.width / 2.f, pic.top + pic.height / 2.f + 60.f, 20, sf::Color(130, 120, 140), true); }
        }
        tape(win_, sf::Vector2f(pic.left + 8.f, pic.top + 4.f), -35.f);
        tape(win_, sf::Vector2f(pic.left + pic.width - 8.f, pic.top + 4.f), 35.f);
        if (written) drawText(win_, fonts_.ui(), "my answer, drawn with the red pen", pic.left + pic.width / 2.f, pic.top + pic.height + 10.f, 15, sf::Color(110, 100, 120), true);
        int stars = save_.stars(d.id);
        for (int i = 0; i < 3 && written; ++i) {                                                    // the stars pop onto the page one by one
            float sk = easeOutBack(clamp01((float)((nbTurn_ - 0.7 - 0.18 * (double)i) / 0.3)));
            sf::Vector2f c(lp.left + 84.f + 50.f * (float)i, lp.top + 530.f);
            drawStar(win_, c, 22.f * sk, Theme::Ink());
            drawStar(win_, c, 18.f * sk, i < stars ? Theme::Gold() : sf::Color(200, 194, 190));
        }
        if (!written) drawText(win_, fonts_.regular, "Not written yet", lp.left + 36.f, lp.top + 520.f, 16, sf::Color(130, 120, 140));
    }
    // ---- the right page: it turns when the selection changes; the text sits on the ruled lines ----
    {
        float turn = clamp01((float)(nbTurn_ / 0.35));
        float sx = 0.08f + 0.92f * (float)std::sin(turn * 1.5708f);
        sf::Transform tr;
        tr.translate(rp.left, rp.top).scale(sx, 1.f);
        sf::RenderStates rs(tr);
        auto put = [&](const std::string& text, float x, float y, unsigned size, sf::Color c, const sf::Font& f) { sf::Text tx; tx.setFont(f); tx.setString(utf8(text)); tx.setCharacterSize(size); tx.setFillColor(c); tx.setPosition(x, y); win_.draw(tx, rs); };
        const float rule0 = 98.f;                                                                       // the first ruled line; every line of text sits on one
        for (float ly = rule0; ly < rp.height - 40.f; ly += 28.f) { sf::RectangleShape l(sf::Vector2f(rp.width - 60.f, 1.f)); l.setPosition(40.f, ly); l.setFillColor(sf::Color(170, 190, 220)); win_.draw(l, rs); }
        sf::RectangleShape mg(sf::Vector2f(2.f, rp.height - 12.f));
        mg.setPosition(30.f, 6.f);
        mg.setFillColor(sf::Color(230, 150, 150));
        win_.draw(mg, rs);
        if (written && ms) {
            put(ms->page.algorithm, 50.f, 22.f, 28, sf::Color(46, 40, 92), fonts_.ui());
            List<std::string> lines = wrapText(fonts_.symbols, ms->page.rule, 18, rp.width - 100.f);
            int n = (int)lines.size() < 7 ? (int)lines.size() : 7;
            for (int i = 0; i < n; ++i) put(lines[(size_t)i], 50.f, rule0 + 28.f * (float)i - 22.f, 18, sf::Color(40, 44, 110), fonts_.symbols);
            float yc = rule0 + 28.f * (float)n + 8.f;
            List<std::string> cl = wrapText(fonts_.ui(), ms->page.complexity, 18, rp.width - 132.f);
            float ch = 30.f + (float)(cl.size() < 3 ? cl.size() : 3) * 22.f;
            sf::RectangleShape cost(sf::Vector2f(rp.width - 100.f, ch));
            cost.setPosition(50.f, yc);
            cost.setFillColor(sf::Color(236, 248, 238));
            cost.setOutlineThickness(2.f);
            cost.setOutlineColor(sf::Color(60, 140, 100));
            win_.draw(cost, rs);
            put("COST", 62.f, yc + 4.f, 13, sf::Color(60, 140, 100), fonts_.ui());
            for (size_t i = 0; i < cl.size() && i < 3; ++i) put(cl[i], 62.f, yc + 22.f + (float)i * 22.f, 17, sf::Color(30, 110, 70), fonts_.ui());
            float yq = yc + ch + 22.f;
            put("Bob says:", 100.f, yq, 16, sf::Color(190, 52, 60), fonts_.ui());
            List<std::string> ql = wrapText(fonts_.regular, ms->win, 15, rp.width - 150.f);
            for (size_t i = 0; i < ql.size() && i < 4; ++i) put(ql[i], 100.f, yq + 24.f + (float)i * 22.f, 15, sf::Color(70, 64, 120), fonts_.regular);
        } else {
            put("This page is still empty.", 50.f, 22.f, 28, sf::Color(150, 142, 160), fonts_.ui());
            const std::string need = unlocked(d.id) ? "Clear this mission and Bob will write down what the algorithm taught him, and draw his answer on the left page." : "Clear the missions before it to open this page.";
            List<std::string> el = wrapText(fonts_.regular, need, 17, rp.width - 110.f);
            for (size_t i = 0; i < el.size(); ++i) put(el[i], 50.f, rule0 + 28.f * (float)i - 22.f, 17, sf::Color(110, 100, 120), fonts_.regular);
        }
    }
    // Bob's little head beside his line (outside the turning transform: it stays put)
    if (written && ms) BobArt::head(win_, Pal::Colour(), sf::Vector2f(rp.left + 76.f, rp.top + 330.f), 0.13f, BobExpr::Grin, 1, 0.5f, t);
    if (written && nbTurn_ > 0.5) {                                                       // the CLEARED stamp lands on the right page
        float k = clamp01((float)((nbTurn_ - 0.5) / 0.3)), sc = 1.f + 1.4f * (1.f - easeOutBack(k));
        sf::Transform st;
        st.translate(rp.left + rp.width - 120.f, rp.top + rp.height - 60.f).rotate(-10.f).scale(sc, sc);
        sf::RenderStates rs(st);
        sf::RectangleShape box(sf::Vector2f(170.f, 52.f));
        box.setOrigin(85.f, 26.f);
        box.setFillColor(sf::Color::Transparent);
        box.setOutlineThickness(4.f);
        box.setOutlineColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * k)));
        win_.draw(box, rs);
        sf::Text tx;
        tx.setFont(fonts_.victory());
        tx.setString("CLEARED");
        tx.setCharacterSize(30);
        tx.setFillColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * k)));
        sf::FloatRect tb = tx.getLocalBounds();
        tx.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
        win_.draw(tx, rs);
    }
    // ---- the index tabs on the right edge (the open one is pulled out) and the back plate ----
    for (size_t i = 0; i < camp.size(); ++i) {
        float tin = easeOutBack(clamp01((float)((t - 0.05 * (double)i) / 0.35)));
        sf::FloatRect tab(1196.f + (1.f - tin) * 90.f, 120.f + 50.f * (float)i, 64.f, 44.f);
        bool sel = (int)i == nbSel_, w = save_.stars(camp[i].id) > 0, hot = tab.contains(mouse);
        sf::Color c = w ? sf::Color(60, 160, 110) : sf::Color(70, 66, 110);
        drawRoundRect(win_, sf::FloatRect(tab.left + (sel ? 0.f : (hot ? 4.f : 10.f)), tab.top, tab.width, tab.height), 8.f, hot || sel ? mixc2(c, sf::Color(255, 255, 255), 0.22f) : c, sel ? Theme::Gold() : Theme::Ink(), sel ? 3.f : 2.f);
        drawText(win_, fonts_.ui(), camp[i].id, tab.left + (sel ? 32.f : (hot ? 36.f : 42.f)), tab.top + 10.f, 18, sel ? sf::Color(255, 244, 200) : Theme::Text(), true);
        if (!w) Ui::padlock(win_, sf::Vector2f(tab.left + (sel ? 12.f : 20.f), tab.top + 22.f), 0.22f, 0.f, true);
    }
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) if (bs[i].id == "#back") Ui::plank(win_, fonts_, bs[i].rect, "Back", bs[i].contains(mouse), false, 20);
}

// ---- the credits: a movie end-roll over the dawn airfield ----------------------------------------------------------------------------------
// Letterbox bars with soft fades, a plane that crosses the sky once, the logo, a "YOUR ESCAPE" recap card (stars, missions, the ten algorithms),
// the names under ruled gold headings, drifting gold dust.  The roll stops with the last line in the middle of the screen; "THE END?" stamps in,
// and a few seconds later the game returns to the map.
void App::drawCredits(sf::Vector2f mouse) {
    (void)mouse;
    const float W = (float)kW, H = (float)kH;
    const float speed = 46.f, barH = 70.f;
    const List<std::string>& lines = story_.creditLines();
    float linesH = 0.f;
    for (size_t i = 0; i < lines.size(); ++i) linesH += hasLower(lines[i]) ? 62.f : 50.f;
    const float contentH = 390.f + 330.f + 100.f + linesH;                              // logo + recap card + title + the lines
    const float holdAge = (contentH - 50.f + 20.f + H * 0.5f - 60.f + 170.f) / speed;                         // the roll stops here
    const float age = (float)creditsAge_ < holdAge ? (float)creditsAge_ : holdAge;
    const float endAge = (float)creditsAge_ - holdAge;                                  // seconds since the roll stopped (negative before)

    sf::RectangleShape bg(sf::Vector2f(W, H));
    bg.setFillColor(sf::Color(10, 8, 30));
    win_.draw(bg);
    if (const sf::Texture* tex = actBackdrop(5)) {
        sf::Sprite sp(*tex);
        sp.setScale(W / 840.f, H / 500.f);
        win_.draw(sp);
    }
    sf::RectangleShape shade(sf::Vector2f(W, H));
    shade.setFillColor(sf::Color(6, 4, 24, 175));
    win_.draw(shade);

    float u = (float)(creditsAge_ / 26.0);                                               // a plane crosses the sky once, with a thin trail and a blinking light
    if (u < 1.f) {
        float px = -120.f + u * (W + 240.f), py = 150.f - 60.f * u;
        sf::RectangleShape tr(sf::Vector2f(210.f, 3.f)); tr.setOrigin(210.f, 1.5f); tr.setPosition(px - 40.f, py + 2.f); tr.setFillColor(sf::Color(255, 255, 255, 40)); win_.draw(tr);
        sf::ConvexShape body(4); body.setPoint(0, sf::Vector2f(px - 42.f, py - 6.f)); body.setPoint(1, sf::Vector2f(px + 44.f, py - 2.f)); body.setPoint(2, sf::Vector2f(px + 50.f, py + 3.f)); body.setPoint(3, sf::Vector2f(px - 42.f, py + 7.f));
        body.setFillColor(sf::Color(226, 230, 244)); body.setOutlineThickness(2.f); body.setOutlineColor(Theme::Ink()); win_.draw(body);
        sf::ConvexShape tail(3); tail.setPoint(0, sf::Vector2f(px - 42.f, py - 6.f)); tail.setPoint(1, sf::Vector2f(px - 54.f, py - 26.f)); tail.setPoint(2, sf::Vector2f(px - 28.f, py - 6.f));
        tail.setFillColor(sf::Color(200, 52, 60)); tail.setOutlineThickness(2.f); tail.setOutlineColor(Theme::Ink()); win_.draw(tail);
        sf::ConvexShape wing(3); wing.setPoint(0, sf::Vector2f(px - 6.f, py)); wing.setPoint(1, sf::Vector2f(px - 22.f, py + 22.f)); wing.setPoint(2, sf::Vector2f(px + 12.f, py + 2.f));
        wing.setFillColor(sf::Color(190, 196, 214)); wing.setOutlineThickness(2.f); wing.setOutlineColor(Theme::Ink()); win_.draw(wing);
        if (std::fmod(time_, 1.0) < 0.5) { sf::CircleShape l(3.f, 8); l.setOrigin(3.f, 3.f); l.setPosition(px - 54.f, py - 26.f); l.setFillColor(sf::Color(255, 90, 90)); win_.draw(l); }
    }
    float walk = std::fmod((float)creditsAge_ * 70.f, W + 200.f) - 100.f;               // Bob strolls along the road the whole time
    Characters::robber(win_, sf::Vector2f(walk, H - 84.f), 1.5f, time_, RobberPose::Walk, 1, save_.outfit());

    float y = H + 20.f - age * speed;
    logo_.draw(win_, fonts_, sf::Vector2f(W / 2.f, y + 140.f), 0.55f, time_);
    y += 390.f;
    {                                                                                    // the recap card
        int cleared = 0;
        for (size_t i = 0; i < levels_.campaign().size(); ++i) if (save_.stars(levels_.campaign()[i].id) >= 1) ++cleared;
        const int total = save_.totalStars();
        const char* algs[10] = {"BFS / DFS", "Dijkstra", "Bellman-Ford", "Kruskal", "Prim", "Kahn", "Two-colouring", "Bridges", "Edmonds-Karp", "Union-Find"};
        sf::FloatRect card(W / 2.f - 330.f, y - 20.f, 660.f, 300.f);
        if (card.top < H && card.top + card.height > 0.f) {
            float prog = clamp01((H - 40.f - card.top) / (H * 0.45f));                  // how far the card has risen: drives the count-up and the chips
            drawRoundRect(win_, sf::FloatRect(card.left + 5.f, card.top + 7.f, card.width, card.height), 16.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
            drawRoundRect(win_, card, 16.f, sf::Color(14, 12, 40, 235), Theme::Gold(), 4.f);
            drawRole(win_, fonts_, TypeRole::Heading, "YOUR ESCAPE", W / 2.f, card.top + 10.f, 34);
            int rating = total >= 24 ? 3 : total >= 12 ? 2 : total >= 1 ? 1 : 0;
            for (int k = 0; k < 3; ++k) {                                               // the rating stars pop in one after another
                float pop = easeOutBack(clamp01((prog - 0.15f - 0.1f * (float)k) / 0.2f));
                drawStar(win_, sf::Vector2f(W / 2.f + (float)(k - 1) * 40.f, card.top + 88.f), 17.f * pop, k < rating ? Theme::Gold() : sf::Color(70, 66, 80), 0.f, Theme::Ink(), 2.f);
            }
            int shownStars = (int)((float)total * clamp01((prog - 0.1f) / 0.5f) + 0.5f), shownMis = (int)((float)cleared * clamp01((prog - 0.1f) / 0.5f) + 0.5f);
            drawInkText(win_, fonts_.ui(), std::to_string(shownStars) + " / 30 stars     " + std::to_string(shownMis) + " / 10 missions", W / 2.f, card.top + 116.f, 24, Theme::Text(), 2.f, true);
            drawText(win_, fonts_.regular, "THE ALGORITHMS BEHIND YOUR ESCAPE", W / 2.f, card.top + 162.f, 14, Theme::Dim(), true);
            for (int k = 0; k < 10; ++k) {
                float cx = card.left + 18.f + (float)(k % 5) * 125.f, cy = card.top + 190.f + (float)(k / 5) * 44.f;
                bool lit = prog > 0.3f + 0.05f * (float)k;                              // the chips light up gold in order
                bool flash = lit && prog < 0.3f + 0.05f * (float)k + 0.12f;
                drawRoundRect(win_, sf::FloatRect(cx, cy, 118.f, 34.f), 10.f, flash ? Theme::Gold() : lit ? sf::Color(52, 46, 110) : sf::Color(28, 26, 66), lit ? Theme::Gold() : sf::Color(90, 84, 130), 2.f);
                drawText(win_, fonts_.ui(), algs[k], cx + 59.f, cy + 6.f, 14, flash ? Theme::Ink() : lit ? Theme::Text() : Theme::Dim(), true);
            }
        }
        y += 330.f;
    }
    drawRole(win_, fonts_, TypeRole::Heading, story_.creditTitle(), W / 2.f, y, 40);
    y += 100.f;
    for (size_t i = 0; i < lines.size(); ++i) {
        bool name = hasLower(lines[i]);
        if (y > -60.f && y < H + 20.f) {
            if (name) drawInkText(win_, fonts_.ui(), lines[i], W / 2.f, y, 44.f, Theme::Text(), 3.f, true);
            else {
                drawInkText(win_, fonts_.ui(), lines[i], W / 2.f, y + 6.f, 22, Theme::Gold(), 2.f, true);
                float half = 12.f * (float)lines[i].size() * 0.55f + 30.f;               // thin gold rules on both sides of a heading
                sf::RectangleShape r(sf::Vector2f(120.f, 2.f)); r.setFillColor(Theme::Gold());
                r.setPosition(W / 2.f - half - 120.f, y + 22.f); win_.draw(r);
                r.setPosition(W / 2.f + half, y + 22.f); win_.draw(r);
            }
        }
        y += name ? 62.f : 50.f;
    }
    for (int i = 0; i < 28; ++i) {                                                       // gold dust drifts up like dust in a projector beam
        float fx = (float)std::fmod(i * 97.0 + 40.0, (double)W), fy = H - (float)std::fmod(time_ * (14.0 + (i % 5) * 6.0) + i * 53.0, (double)H);
        float tw = 0.5f + 0.5f * (float)std::sin(time_ * 3.0 + i);
        sf::CircleShape d(1.5f + (float)(i % 3) * 0.6f, 8); d.setOrigin(2.f, 2.f); d.setPosition(fx, fy);
        d.setFillColor(sf::Color(255, 220, 130, (sf::Uint8)(40 + 120 * tw))); win_.draw(d);
    }
    if (endAge > 0.f) {                                                                  // the roll has stopped: THE END? stamps in over a dimmed picture
        sf::RectangleShape dim(sf::Vector2f(W, H)); dim.setFillColor(sf::Color(4, 3, 14, (sf::Uint8)(150.f * clamp01(endAge / 0.8f)))); win_.draw(dim);
        float k = easeOutBack(clamp01((endAge - 0.5f) / 0.5f));
        if (k > 0.01f) {
            float cx = W / 2.f, cy = H / 2.f + 190.f;                                   // the stamp grows from nothing with a little overshoot
            drawRoundRect(win_, sf::FloatRect(cx - 230.f * k, cy - 52.f * k, 460.f * k, 104.f * k), 14.f, sf::Color(14, 12, 40, 240), Theme::Gold(), 5.f);
            drawRole(win_, fonts_, TypeRole::Heading, "THE END?", cx, cy - 42.f * k, (unsigned)(64.f * k));
        }
    }
    for (int side = 0; side < 2; ++side) {                                               // letterbox bars with a soft fade so lines slide in and out of the dark
        sf::VertexArray v(sf::Quads, 8);
        float top = side == 0 ? 0.f : H - barH, bot = side == 0 ? barH : H;
        sf::Color solid(4, 3, 14), clear(4, 3, 14, 0);
        float g0 = side == 0 ? bot : top, g1 = side == 0 ? bot + 60.f : top - 60.f;
        v[0] = sf::Vertex(sf::Vector2f(0.f, top), solid); v[1] = sf::Vertex(sf::Vector2f(W, top), solid);
        v[2] = sf::Vertex(sf::Vector2f(W, bot), solid); v[3] = sf::Vertex(sf::Vector2f(0.f, bot), solid);
        v[4] = sf::Vertex(sf::Vector2f(0.f, g0), solid); v[5] = sf::Vertex(sf::Vector2f(W, g0), solid);
        v[6] = sf::Vertex(sf::Vector2f(W, g1), clear); v[7] = sf::Vertex(sf::Vector2f(0.f, g1), clear);
        win_.draw(v);
    }
    drawText(win_, fonts_.regular, "Click or press Esc to skip", W - 250.f, H - 44.f, 14, Theme::Dim(), false);
    if (endAge > 5.f) finishCredits();
}
