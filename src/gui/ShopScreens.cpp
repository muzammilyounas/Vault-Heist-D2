#include "App.h"
#include "BobArt.h"
#include <cmath>
#include "Cartoon.h"
#include "Characters.h"
#include "Dungeon.h"
#include "Theme.h"
#include "UiKit.h"
#include "ViewClip.h"

// ---------------------------------------------------------------------------------------------------------------------------------------
// Cheat codes, the cheat list page and the gem shop ("Black Market").  The rules of the cheats live in game/Cheats.h and Level::activateCheat;
// this file only reads the typed letters and draws.
// ---------------------------------------------------------------------------------------------------------------------------------------
namespace {
bool startsWith(const std::string& s, const std::string& prefix) { return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0; }

sf::Color cheatColor(int c) {
    switch (c) {
        case CheatCode::Ghost: return sf::Color(110, 170, 255);
        case CheatCode::Smoke: return sf::Color(190, 190, 205);
        case CheatCode::Ending: return sf::Color(255, 150, 190);
        default: return sf::Color(240, 176, 40);
    }
}
std::string outfitName(int s) { switch (s) { case 1: return "Crimson"; case 2: return "Royal"; case 3: return "Golden"; default: return "Classic"; } }
std::string torchName(int s) { switch (s) { case 1: return "Blue"; case 2: return "Emerald"; case 3: return "Violet"; case 4: return "Rose"; default: return "Classic orange"; } }
sf::Color outfitColor(int s) { switch (s) { case 1: return sf::Color(214, 58, 58); case 2: return sf::Color(126, 78, 200); case 3: return sf::Color(255, 208, 90); default: return sf::Color(245, 245, 245); } }
sf::Color torchColor(int s) { switch (s) { case 1: return sf::Color(40, 140, 255); case 2: return sf::Color(36, 200, 98); case 3: return sf::Color(168, 78, 255); case 4: return sf::Color(255, 60, 140); default: return sf::Color(255, 112, 28); } }
std::string itemTitle(int i) { return i == ShopItem::CityPass ? "CITY PASS" : i == ShopItem::Outfit ? "ESCAPE OUTFITS" : "TORCH COLOURS"; }
std::string itemText(int i) {
    switch (i) {
        case ShopItem::CityPass: return "A forged pass that opens every mission for good, so you can jump straight to any act. Stars still have to be earned by playing.";
        case ShopItem::Outfit: return "Bob changes clothes before the escape: crimson, royal or golden. Only the colours change, never the game.";
        default: return "Light every torch of the vault in blue, emerald, violet or rose. Looks only: no effect on play.";
    }
}
void gemIcon(sf::RenderTarget& w, sf::Vector2f c, float s) {
    sf::ConvexShape g(6);
    const sf::Vector2f p[6] = {sf::Vector2f(0.f, -1.f), sf::Vector2f(0.85f, -0.38f), sf::Vector2f(0.85f, 0.38f), sf::Vector2f(0.f, 1.f), sf::Vector2f(-0.85f, 0.38f), sf::Vector2f(-0.85f, -0.38f)};
    for (int k = 0; k < 6; ++k) g.setPoint((size_t)k, sf::Vector2f(c.x + p[k].x * s, c.y + p[k].y * s));
    g.setFillColor(sf::Color(238, 78, 124));
    g.setOutlineThickness(2.f);
    g.setOutlineColor(Theme::Ink());
    w.draw(g);
    sf::ConvexShape top(3);
    top.setPoint(0, sf::Vector2f(c.x, c.y - s));
    top.setPoint(1, sf::Vector2f(c.x + 0.85f * s, c.y - 0.38f * s));
    top.setPoint(2, sf::Vector2f(c.x - 0.85f * s, c.y - 0.38f * s));
    top.setFillColor(sf::Color(255, 160, 192));
    w.draw(top);
}
}  // namespace

// ---- typed cheat codes ------------------------------------------------------------------------------------------------------------
// Letter keys are collected; while they still spell the beginning of a code the key is swallowed, so typing "GHOSTMODE" in a mission never
// fires the H (hint) or M (mute) hotkeys on the way.
bool App::cheatKey(sf::Keyboard::Key key) {
    if (key < sf::Keyboard::A || key > sf::Keyboard::Z) { cheatBuf_.clear(); return false; }
    char ch = (char)('A' + (key - sf::Keyboard::A));
    for (int pass = 0; pass < 2; ++pass) {
        std::string cand = pass == 0 ? cheatBuf_ + ch : std::string(1, ch);
        for (int k = 0; k < CheatCode::Count; ++k) {
            std::string code = CheatInfo::code(k);
            if (!startsWith(code, cand)) continue;
            cheatBuf_ = cand;
            if (cand == code) { cheatBuf_.clear(); runCheat(k); }
            return true;
        }
    }
    cheatBuf_.clear();
    return false;
}

void App::showBanner(const std::string& title, const std::string& sub, int cheat) { bannerText_ = title; bannerSub_ = sub; bannerCheat_ = cheat; bannerAge_ = 0.0; }

void App::runCheat(int code) {
    if (CheatInfo::inMissionOnly(code) && !(screen_ == Scr::Play && level_ && level_->status == LevelStatus::Playing)) {
        sound_.play(Sfx::Locked);
        showBanner(CheatInfo::title(code), "Type this code while a mission is running", code);
        return;
    }
    if (code == CheatCode::OpenAll) cheatOpenAll_ = true;
    else if (code == CheatCode::Ending) { sound_.play(Sfx::Sting); showBanner(CheatInfo::title(code), CheatInfo::subtitle(code), code); previewMode_ = false; startFinale(); return; }
    else level_->activateCheat(code);
    sound_.play(Sfx::Sting);
    showBanner(CheatInfo::title(code), CheatInfo::subtitle(code), code);
}

void App::drawBanner() {
    if (bannerAge_ > 3.2 || bannerCheat_ < 0 || screen_ == Scr::Cheats) return;                // (the cheat page shows its own stamps)
    float a = (float)minOf(1.0, minOf(bannerAge_ * 5.0, (3.2 - bannerAge_) * 2.5));
    float slide = (1.f - easeOutBack(clamp01((float)(bannerAge_ / 0.4)))) * -80.f;
    sf::FloatRect r(340.f, 10.f + slide, 600.f, 66.f);
    drawRoundRect(win_, sf::FloatRect(r.left + 4.f, r.top + 5.f, r.width, r.height), 16.f, sf::Color(0, 0, 0, (sf::Uint8)(120.f * a)), sf::Color::Transparent);
    drawRoundRect(win_, r, 16.f, sf::Color(20, 16, 52, (sf::Uint8)(240.f * a)), withAlpha(cheatColor(bannerCheat_), a), 4.f);
    drawInkText(win_, fonts_.ui(), bannerText_, r.left + r.width / 2.f, r.top + 6.f, 28, withAlpha(cheatColor(bannerCheat_), a), 3.f, true);
    drawText(win_, fonts_.regular, bannerSub_, r.left + r.width / 2.f, r.top + 40.f, 15, withAlpha(Theme::Text(), a), true);
}

// ---- the cheat list ---------------------------------------------------------------------------------------------------------------
// ---- the cheat page: a spy dossier on the night desk.  The folder opens, Bob's polaroid is clipped on, every code is a paper card with a sketch, the scope chips (where it
// works) and a status stamp; a typewriter slip at the bottom shows what you type, so a code can be tried right here. -------------------------------------------------------------
static void scopeChips(sf::RenderTarget& w, const Fonts& f, sf::Vector2f p, int cheat) {
    const char* names[3] = {"MENU", "MAP", "MISSION"};
    for (int i = 0; i < 3; ++i) {
        bool on = cheat == CheatCode::OpenAll || cheat == CheatCode::Ending || i == 2;
        float x = p.x + (float)i * 72.f;
        drawRoundRect(w, sf::FloatRect(x, p.y, 66.f, 22.f), 8.f, on ? sf::Color(40, 120, 90) : sf::Color(200, 196, 190), Theme::Ink(), 2.f);
        drawText(w, f.ui(), names[i], x + 33.f, p.y + 2.f, 13, on ? sf::Color(220, 255, 235) : sf::Color(130, 124, 140), true);
    }
}

// a little sketch for every code: a key, a ghost, a smoke puff, a film clapper
static void cheatSketch(sf::RenderTarget& w, sf::Vector2f c, int k, double time) {
    const sf::Color pen(46, 40, 92);
    auto circ = [&](sf::Vector2f p, float r, sf::Color fill, float th = 3.f) { sf::CircleShape e(r, 24); e.setOrigin(r, r); e.setPosition(p); e.setFillColor(fill); e.setOutlineThickness(th); e.setOutlineColor(pen); w.draw(e); };
    if (k == CheatCode::OpenAll) {                                                       // a key with a wobble
        float rot = 6.f * (float)std::sin(time * 2.0);
        sf::Transform tr; tr.translate(c).rotate(-35.f + rot); sf::RenderStates rs(tr);
        sf::CircleShape bow(18.f, 24); bow.setOrigin(18.f, 18.f); bow.setPosition(-26.f, 0.f); bow.setFillColor(sf::Color(250, 214, 90)); bow.setOutlineThickness(4.f); bow.setOutlineColor(pen); w.draw(bow, rs);
        sf::CircleShape hole(7.f, 16); hole.setOrigin(7.f, 7.f); hole.setPosition(-26.f, 0.f); hole.setFillColor(sf::Color(250, 246, 232)); hole.setOutlineThickness(3.f); hole.setOutlineColor(pen); w.draw(hole, rs);
        sf::RectangleShape shaft(sf::Vector2f(60.f, 9.f)); shaft.setPosition(-10.f, -4.5f); shaft.setFillColor(sf::Color(250, 214, 90)); shaft.setOutlineThickness(3.f); shaft.setOutlineColor(pen); w.draw(shaft, rs);
        for (int i = 0; i < 2; ++i) { sf::RectangleShape tooth(sf::Vector2f(8.f, 15.f)); tooth.setPosition(30.f + (float)i * 14.f, 4.f); tooth.setFillColor(sf::Color(250, 214, 90)); tooth.setOutlineThickness(3.f); tooth.setOutlineColor(pen); w.draw(tooth, rs); }
    } else if (k == CheatCode::Ghost) {                                                  // a floating ghost
        float bob = 5.f * (float)std::sin(time * 2.2);
        sf::Vector2f g(c.x, c.y + bob);
        sf::ConvexShape body(10);
        for (int i = 0; i < 6; ++i) { float a = 3.14159265f * (float)i / 5.f; body.setPoint((size_t)i, sf::Vector2f(g.x - std::cos(a) * 30.f, g.y - std::sin(a) * 34.f)); }
        body.setPoint(6, sf::Vector2f(g.x + 30.f, g.y + 34.f)); body.setPoint(7, sf::Vector2f(g.x + 10.f, g.y + 24.f)); body.setPoint(8, sf::Vector2f(g.x - 10.f, g.y + 34.f)); body.setPoint(9, sf::Vector2f(g.x - 30.f, g.y + 24.f));
        body.setFillColor(sf::Color(236, 244, 255)); body.setOutlineThickness(4.f); body.setOutlineColor(pen); w.draw(body);
        circ(sf::Vector2f(g.x - 10.f, g.y - 6.f), 4.f, pen, 0.f); circ(sf::Vector2f(g.x + 10.f, g.y - 6.f), 4.f, pen, 0.f);
        sf::CircleShape mouth(5.f, 14); mouth.setOrigin(5.f, 5.f); mouth.setPosition(g.x, g.y + 10.f); mouth.setFillColor(pen); w.draw(mouth);
    } else if (k == CheatCode::Smoke) {                                                  // a puff of smoke that rises and fades
        for (int i = 0; i < 5; ++i) {
            float ph = (float)std::fmod(time * 0.5 + i * 0.2, 1.0);
            circ(sf::Vector2f(c.x + (float)(i - 2) * 14.f, c.y + 26.f - ph * 46.f), 12.f + 10.f * ph, sf::Color(220, 220, 232, (sf::Uint8)(255.f * (1.f - ph))), 3.f * (1.f - ph));
        }
    } else {                                                                              // a film clapper
        sf::RectangleShape bd(sf::Vector2f(76.f, 44.f)); bd.setOrigin(38.f, 0.f); bd.setPosition(c.x, c.y - 4.f); bd.setFillColor(sf::Color(40, 36, 70)); bd.setOutlineThickness(4.f); bd.setOutlineColor(pen); w.draw(bd);
        float open = 18.f * (0.5f + 0.5f * (float)std::sin(time * 3.0));
        sf::Transform tr; tr.translate(c.x - 38.f, c.y - 4.f).rotate(-open); sf::RenderStates rs(tr);
        sf::RectangleShape arm(sf::Vector2f(76.f, 14.f)); arm.setOrigin(0.f, 14.f); arm.setFillColor(sf::Color(250, 246, 232)); arm.setOutlineThickness(4.f); arm.setOutlineColor(pen); w.draw(arm, rs);
        for (int i = 0; i < 4; ++i) { sf::RectangleShape st(sf::Vector2f(10.f, 14.f)); st.setOrigin(0.f, 14.f); st.setPosition(6.f + (float)i * 18.f, 0.f); st.setFillColor(sf::Color(40, 36, 70)); w.draw(st, rs); }
        drawStar(w, sf::Vector2f(c.x, c.y + 24.f), 10.f, sf::Color(250, 214, 90));
    }
}

void App::drawCheatList(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH;
    const double t = screenAge_;
    // the night desk, a warm lamp
    sf::VertexArray bgv(sf::Quads, 4);
    bgv[0] = sf::Vertex(sf::Vector2f(0.f, 0.f), sf::Color(28, 22, 58)); bgv[1] = sf::Vertex(sf::Vector2f(W, 0.f), sf::Color(28, 22, 58));
    bgv[2] = sf::Vertex(sf::Vector2f(W, H), sf::Color(8, 6, 24)); bgv[3] = sf::Vertex(sf::Vector2f(0.f, H), sf::Color(8, 6, 24));
    win_.draw(bgv);
    for (int i = 0; i < 26; ++i) { sf::RectangleShape pl(sf::Vector2f(W, 2.f)); pl.setPosition(0.f, (float)i * 32.f); pl.setFillColor(sf::Color(255, 255, 255, 6)); win_.draw(pl); }
    drawGlow(win_, sf::FloatRect(-80.f, -60.f, 460.f, 340.f), 180.f, sf::Color(255, 190, 90), 0.20f + 0.04f * (float)std::sin(t * 1.5));
    // the folder opens: the cover swings up (scale in y) in the first half second
    float open = clamp01((float)(t / 0.55)), ease = open * open * (3.f - 2.f * open);
    sf::FloatRect folder(110.f, 54.f, 1060.f, 640.f);
    drawRoundRect(win_, sf::FloatRect(folder.left + 8.f, folder.top + 11.f, folder.width, folder.height), 16.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
    drawRoundRect(win_, sf::FloatRect(folder.left + 18.f, folder.top - 8.f, folder.width - 36.f, 40.f), 12.f, sf::Color(196, 164, 110), Theme::Ink(), 4.f);    // the back leaf of the folder
    drawRoundRect(win_, folder, 16.f, sf::Color(228, 200, 146), Theme::Ink(), 5.f);
    drawRoundRect(win_, sf::FloatRect(folder.left + 400.f, folder.top - 30.f, 300.f, 44.f), 12.f, sf::Color(228, 200, 146), Theme::Ink(), 5.f);               // the index tab
    drawText(win_, fonts_.ui(), "CASE FILE: BOB", folder.left + 550.f, folder.top - 25.f, 22, sf::Color(90, 50, 30), true);
    if (ease < 1.f) {                                                                         // the cover still closing over the papers (a lid that lifts)
        sf::RectangleShape lid(sf::Vector2f(folder.width, folder.height * (1.f - ease)));
        lid.setPosition(folder.left, folder.top + folder.height * ease);
        lid.setFillColor(sf::Color(214, 184, 126));
        lid.setOutlineThickness(5.f);
        lid.setOutlineColor(Theme::Ink());
        win_.draw(lid);
    }
    // the header: the title on a strip of tape, the TOP SECRET stamp slams down, Bob's polaroid
    float hk = clamp01((float)((t - 0.5) / 0.4));
    drawText(win_, fonts_.ui(), "CHEAT CODES", folder.left + 40.f, folder.top + 22.f, 46, sf::Color(70, 40, 30));
    sf::RectangleShape under(sf::Vector2f(textWidth(fonts_.ui(), "CHEAT CODES", 46) * hk, 5.f));
    under.setPosition(folder.left + 40.f, folder.top + 78.f);
    under.setFillColor(sf::Color(190, 52, 60));
    win_.draw(under);
    drawText(win_, fonts_.regular, "Type a code anywhere: on this page, the menu, the map or in a mission.", folder.left + 40.f, folder.top + 92.f, 15, sf::Color(100, 70, 50));
    drawText(win_, fonts_.regular, "A cheated mission earns at most 1 star, and the Validator still checks every answer.", folder.left + 40.f, folder.top + 112.f, 13, sf::Color(130, 100, 80));
    {   // the polaroid
        sf::Transform tr;
        tr.translate(folder.left + 700.f, folder.top + 90.f).rotate(5.f);
        sf::RenderStates rs(tr);
        sf::RectangleShape sh(sf::Vector2f(96.f, 112.f)); sh.setOrigin(48.f, 56.f); sh.setPosition(5.f, 6.f); sh.setFillColor(sf::Color(0, 0, 0, 60)); win_.draw(sh, rs);
        sf::RectangleShape ph(sf::Vector2f(96.f, 112.f)); ph.setOrigin(48.f, 56.f); ph.setFillColor(sf::Color(252, 250, 244)); ph.setOutlineThickness(2.f); ph.setOutlineColor(Theme::Ink()); win_.draw(ph, rs);
        sf::RectangleShape pic(sf::Vector2f(80.f, 78.f)); pic.setOrigin(40.f, 39.f); pic.setPosition(0.f, -10.f); pic.setFillColor(sf::Color(60, 66, 130)); win_.draw(pic, rs);
    }
    BobArt::head(win_, Pal::Colour(), sf::Vector2f(folder.left + 702.f, folder.top + 84.f), 0.2f, BobExpr::Smirk, 1, 0.4f, t);
    drawText(win_, fonts_.ui(), "SUBJECT: BOB", folder.left + 702.f, folder.top + 134.f, 13, sf::Color(90, 60, 50), true);
    for (int i = 0; i < 2; ++i) { sf::RectangleShape tp(sf::Vector2f(36.f, 14.f)); tp.setOrigin(18.f, 7.f); tp.setPosition(folder.left + 668.f + (float)i * 68.f, folder.top + 16.f); tp.setRotation(i ? 28.f : -28.f); tp.setFillColor(sf::Color(255, 224, 130, 190)); win_.draw(tp); }
    {   // TOP SECRET stamp
        float sk = easeOutBack(clamp01((float)((t - 0.7) / 0.35))), sc = 1.f + 1.8f * (1.f - sk);
        sf::Transform st;
        st.translate(folder.left + 890.f, folder.top + 82.f).rotate(-8.f).scale(sc, sc);
        sf::RenderStates rs(st);
        sf::RectangleShape stamp(sf::Vector2f(240.f, 60.f)); stamp.setOrigin(120.f, 30.f); stamp.setFillColor(sf::Color::Transparent); stamp.setOutlineThickness(5.f); stamp.setOutlineColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * clamp01(sk)))); win_.draw(stamp, rs);
        sf::Text tx; tx.setFont(fonts_.victory()); tx.setString("TOP SECRET"); tx.setCharacterSize(34); tx.setFillColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * clamp01(sk))));
        sf::FloatRect tb = tx.getLocalBounds(); tx.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f); win_.draw(tx, rs);
    }
    // the four cards, dropping onto the folder one after another; the hovered one lifts and straightens
    const float cw = 486.f, ch = 196.f;
    for (int k = 0; k < CheatCode::Count; ++k) {
        sf::FloatRect slot(folder.left + 36.f + (float)(k % 2) * (cw + 24.f), folder.top + 150.f + (float)(k / 2) * (ch + 22.f), cw, ch);
        bool hot = slot.contains(mouse);
        float dk = easeOutBack(clamp01((float)((t - 0.9 - 0.15 * (double)k) / 0.45)));
        if (dk <= 0.f) continue;
        float tilt = (k % 2 ? 1.2f : -1.2f) * (hot ? 0.2f : 1.f);
        sf::Transform ct;
        ct.translate(slot.left + cw / 2.f, slot.top + ch / 2.f - (1.f - dk) * 120.f - (hot ? 6.f : 0.f)).rotate(tilt).scale(0.9f + 0.1f * dk, 0.9f + 0.1f * dk);
        sf::RenderStates cs(ct);
        sf::RectangleShape sh(sf::Vector2f(cw, ch)); sh.setOrigin(cw / 2.f, ch / 2.f); sh.setPosition(7.f, 9.f); sh.setFillColor(sf::Color(0, 0, 0, hot ? 70 : 50)); win_.draw(sh, cs);
        sf::RectangleShape paper(sf::Vector2f(cw, ch)); paper.setOrigin(cw / 2.f, ch / 2.f); paper.setFillColor(sf::Color(252, 248, 236)); paper.setOutlineThickness(3.f); paper.setOutlineColor(Theme::Ink()); win_.draw(paper, cs);
        sf::Color cc = k == 0 ? sf::Color(200, 130, 20) : k == 1 ? sf::Color(40, 90, 200) : k == 2 ? sf::Color(110, 110, 130) : sf::Color(200, 60, 130);
        sf::RectangleShape bar(sf::Vector2f(8.f, ch - 28.f)); bar.setOrigin(0.f, (ch - 28.f) / 2.f); bar.setPosition(-cw / 2.f + 14.f, 0.f); bar.setFillColor(cc); win_.draw(bar, cs);
        auto put = [&](const std::string& text, float x, float y, unsigned size, sf::Color c, const sf::Font& f) { sf::Text tx; tx.setFont(f); tx.setString(utf8(text)); tx.setCharacterSize(size); tx.setFillColor(c); tx.setPosition(x, y); win_.draw(tx, cs); };
        put(CheatInfo::code(k), -cw / 2.f + 34.f, -ch / 2.f + 10.f, 34, cc, fonts_.ui());
        put(CheatInfo::title(k), -cw / 2.f + 34.f, -ch / 2.f + 52.f, 17, sf::Color(60, 50, 80), fonts_.ui());
        List<std::string> ls = wrapText(fonts_.regular, CheatInfo::effect(k), 14, cw - 190.f);
        for (size_t i = 0; i < ls.size() && i < 5; ++i) put(ls[i], -cw / 2.f + 34.f, -ch / 2.f + 82.f + (float)i * 19.f, 14, sf::Color(60, 56, 70), fonts_.regular);
        // the sketch on the right
        sf::Vector2f sp(slot.left + cw - 80.f, slot.top + 70.f);
        cheatSketch(win_, sp, k, time_);
        scopeChips(win_, fonts_, sf::Vector2f(slot.left + 40.f, slot.top + ch - 36.f), k);
        // a real paper clip: a rounded loop on the top edge
        sf::RectangleShape clip(sf::Vector2f(14.f, 40.f)); clip.setOrigin(7.f, 0.f); clip.setPosition(slot.left + cw - 70.f, slot.top - 14.f); clip.setFillColor(sf::Color(0, 0, 0, 0)); clip.setOutlineThickness(3.f); clip.setOutlineColor(sf::Color(160, 164, 190)); win_.draw(clip);
        // status stamps: ACTIVE for OPENALL while it is on; ACCEPTED when you just typed the code; a note when a mission-only code is typed outside one
        bool justTyped = bannerCheat_ == k && bannerAge_ < 3.0;
        std::string stampText;
        sf::Color stampCol(40, 130, 80);
        if (k == CheatCode::OpenAll && cheatOpenAll_) stampText = "ACTIVE";
        if (justTyped) {
            if (CheatInfo::inMissionOnly(k)) { stampText = "TRY IT IN A MISSION"; stampCol = sf::Color(200, 120, 20); }
            else stampText = "ACCEPTED";
        }
        if (!stampText.empty()) {
            float sk = justTyped ? easeOutBack(clamp01((float)(bannerAge_ / 0.3))) : 1.f, sc2 = 1.f + 1.4f * (1.f - sk);
            sf::Transform st2;
            st2.translate(slot.left + cw - 150.f, slot.top + ch - 76.f).rotate(-9.f).scale(sc2, sc2);
            sf::RenderStates rs2(st2);
            float tw2 = textWidth(fonts_.ui(), stampText, 22) + 28.f;
            sf::RectangleShape sb(sf::Vector2f(tw2, 38.f)); sb.setOrigin(tw2 / 2.f, 19.f); sb.setFillColor(sf::Color::Transparent); sb.setOutlineThickness(4.f); sb.setOutlineColor(withAlpha(stampCol, 0.85f)); win_.draw(sb, rs2);
            sf::Text st; st.setFont(fonts_.ui()); st.setString(stampText); st.setCharacterSize(22); st.setFillColor(withAlpha(stampCol, 0.85f));
            sf::FloatRect sbb = st.getLocalBounds(); st.setOrigin(sbb.left + sbb.width / 2.f, sbb.top + sbb.height / 2.f); win_.draw(st, rs2);
        }
    }
    // the typewriter slip: what you type appears letter by letter
    {
        sf::FloatRect slip(folder.left + 36.f, folder.top + folder.height - 56.f, 520.f, 38.f);
        drawRoundRect(win_, slip, 6.f, sf::Color(250, 246, 232), Theme::Ink(), 3.f);
        drawText(win_, fonts_.symbols, "TYPE A CODE >  " + cheatBuf_ + (std::fmod(time_, 1.0) < 0.5 ? "_" : " "), slip.left + 16.f, slip.top + 6.f, 20, sf::Color(70, 40, 30));
    }
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) Ui::plank(win_, fonts_, bs[i].rect, bs[i].label, bs[i].contains(mouse), false, 20);
}

// ---- the gem shop -----------------------------------------------------------------------------------------------------------------
sf::Vector2f App::shopSwatch(int item, int k) const {
    sf::FloatRect r = shopCard(item);
    int n = item == ShopItem::Outfit ? ShopItem::OutfitStyles : ShopItem::TorchStyles;
    float gap = 50.f, x0 = r.left + r.width / 2.f - gap * (float)(n - 1) / 2.f;
    return sf::Vector2f(x0 + gap * (float)k, r.top + 360.f);
}

// ---- the Black Market: a back-alley stall at night.  The city behind a striped awning, string lights, a flickering neon sign, a hooded fence who comments on
// every purchase, a cat on the counter, three glass display cases with hanging price tags. ------------------------------------------------------------------------
void App::drawShop(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const double t = screenAge_;
    for (int i = 0; i < ShopItem::Count; ++i) shopHover_[i] += ((shopCard(i).contains(mouse) ? 1.f : 0.f) - shopHover_[i]) * 0.18f;
    // ---- the alley: the city, a dark wall, the awning, the counter ----
    sf::RectangleShape base(sf::Vector2f(W, H));
    base.setFillColor(sf::Color(10, 8, 30));
    win_.draw(base);
    if (const sf::Texture* bg = actBackdrop(1)) { sf::Sprite sp(*bg); sp.setScale(W / 840.f, H / 500.f); win_.draw(sp); }
    sf::RectangleShape wall(sf::Vector2f(W, H));
    wall.setFillColor(sf::Color(8, 6, 28, 175));
    win_.draw(wall);
    for (int i = 0; i < 16; ++i) {                                                           // the striped awning with a scalloped edge
        float x = (float)i * W / 16.f;
        sf::Color col = i % 2 ? sf::Color(40, 44, 120) : sf::Color(200, 160, 60);
        sf::RectangleShape st(sf::Vector2f(W / 16.f, 46.f));
        st.setPosition(x, 0.f);
        st.setFillColor(col);
        win_.draw(st);
        sf::CircleShape sc(W / 32.f, 20);
        sc.setOrigin(W / 32.f, W / 32.f);
        sc.setScale(1.f, 0.55f);
        sc.setPosition(x + W / 32.f, 46.f);
        sc.setFillColor(col);
        sc.setOutlineThickness(2.f);
        sc.setOutlineColor(Theme::Ink());
        win_.draw(sc);
    }
    for (int i = 0; i < 28; ++i) {                                                           // string lights sag across the alley and twinkle
        float u = (float)i / 27.f, x = u * W, seg = u * 4.f, fr = seg - std::floor(seg), y = 62.f + 56.f * fr * (1.f - fr);             // four sagging cables
        float tw = 0.55f + 0.45f * (float)std::sin(time_ * 3.0 + (double)i * 1.7);
        sf::Color bulb = i % 3 == 0 ? sf::Color(255, 120, 190) : i % 3 == 1 ? sf::Color(255, 214, 110) : sf::Color(130, 220, 255);
        drawGlow(win_, sf::FloatRect(x - 10.f, y - 10.f, 20.f, 20.f), 14.f, bulb, 0.45f * tw);
        sf::CircleShape b(3.5f, 10);
        b.setOrigin(3.5f, 3.5f);
        b.setPosition(x, y);
        b.setFillColor(bulb);
        win_.draw(b);
    }
    // the sign board and its neon letters (a slow, rare flicker)
    {
        float flick = std::fmod(time_, 4.7) > 4.55 ? 0.35f : 1.f;
        drawRoundRect(win_, sf::FloatRect(cx - 220.f, 4.f, 440.f, 56.f), 12.f, sf::Color(10, 8, 28, 240), sf::Color(120, 90, 60), 3.f);
        drawGlow(win_, sf::FloatRect(cx - 220.f, 4.f, 440.f, 56.f), 50.f, sf::Color(255, 70, 160), 0.30f * flick);
        for (int k = 2; k >= 0; --k) drawRole(win_, fonts_, TypeRole::Heading, "BLACK MARKET", cx, 8.f, 40, true, withAlpha(sf::Color(255, 120, 190), (k == 0 ? 1.f : 0.14f) * flick));
    }
    // the fence: a hood, a shadowed face with glowing eyes, a hand with a gem; his eyes widen when you buy
    const bool bought = shopToastAge_ < 2.2 && shopToastOk_;
    {
        sf::Vector2f f(1200.f, 118.f);
        sf::ConvexShape cloak(4);
        cloak.setPoint(0, f + sf::Vector2f(-46.f, 0.f)); cloak.setPoint(1, f + sf::Vector2f(46.f, 0.f)); cloak.setPoint(2, f + sf::Vector2f(60.f, 22.f)); cloak.setPoint(3, f + sf::Vector2f(-60.f, 22.f));
        cloak.setFillColor(sf::Color(18, 14, 36));
        cloak.setOutlineThickness(3.f);
        cloak.setOutlineColor(Theme::Ink());
        win_.draw(cloak);
        sf::ConvexShape hood(3);
        hood.setPoint(0, f + sf::Vector2f(-44.f, 2.f)); hood.setPoint(1, f + sf::Vector2f(44.f, 2.f)); hood.setPoint(2, f + sf::Vector2f(0.f, -74.f));
        hood.setFillColor(sf::Color(22, 18, 44));
        hood.setOutlineThickness(3.f);
        hood.setOutlineColor(Theme::Ink());
        win_.draw(hood);
        sf::CircleShape face(24.f, 20);
        face.setOrigin(24.f, 24.f);
        face.setScale(1.f, 1.15f);
        face.setPosition(f.x, f.y - 22.f);
        face.setFillColor(sf::Color(6, 4, 16));
        win_.draw(face);
        bool blink = std::fmod(time_, 3.4) > 3.25;
        float er = bought ? 6.f : 4.f;
        for (int e = 0; e < 2; ++e) {
            sf::CircleShape eye(er, 12);
            eye.setOrigin(er, er);
            eye.setScale(1.f, blink ? 0.15f : 1.f);
            eye.setPosition(f.x - 11.f + 22.f * (float)e, f.y - 26.f);
            eye.setFillColor(sf::Color(255, 222, 100));
            win_.draw(eye);
        }
        sf::Vector2f hand(f.x - 46.f, f.y + 24.f + 3.f * (float)std::sin(time_ * 2.0));
        drawGlow(win_, sf::FloatRect(hand.x - 20.f, hand.y - 20.f, 40.f, 40.f), 24.f, sf::Color(255, 100, 170), 0.45f);
        gemIcon(win_, hand, 11.f);
        drawStar(win_, hand + sf::Vector2f(12.f, -12.f), 4.f + 2.f * (float)std::sin(time_ * 5.0), sf::Color(255, 244, 200), (float)(time_ * 60.0));
    }
    // the counter along the bottom, a lamp, and a cat with a swinging tail
    {
        sf::RectangleShape counter(sf::Vector2f(W, 50.f));
        counter.setPosition(0.f, H - 44.f);
        counter.setFillColor(sf::Color(78, 56, 52));
        counter.setOutlineThickness(3.f);
        counter.setOutlineColor(Theme::Ink());
        win_.draw(counter);
        for (int i = 0; i < 14; ++i) { sf::RectangleShape pl(sf::Vector2f(2.f, 50.f)); pl.setPosition((float)i * 96.f, H - 44.f); pl.setFillColor(sf::Color(50, 36, 36)); win_.draw(pl); }
        sf::Vector2f cat(1100.f, H - 44.f);
        float tail = 14.f * (float)std::sin(time_ * 2.5);
        sf::VertexArray tl(sf::LineStrip, 4);
        tl[0] = sf::Vertex(cat + sf::Vector2f(18.f, -6.f), sf::Color(10, 8, 20)); tl[1] = sf::Vertex(cat + sf::Vector2f(34.f, -2.f + tail * 0.3f), sf::Color(10, 8, 20));
        tl[2] = sf::Vertex(cat + sf::Vector2f(44.f, -16.f + tail), sf::Color(10, 8, 20)); tl[3] = sf::Vertex(cat + sf::Vector2f(40.f, -30.f + tail), sf::Color(10, 8, 20));
        for (int k = -1; k <= 1; ++k) { sf::VertexArray tk(sf::LineStrip, 4); for (int q = 0; q < 4; ++q) tk[(size_t)q] = sf::Vertex(tl[(size_t)q].position + sf::Vector2f((float)k, 0.f), sf::Color(10, 8, 20)); win_.draw(tk); }
        sf::CircleShape body(18.f, 20);
        body.setOrigin(18.f, 18.f);
        body.setScale(1.1f, 1.f);
        body.setPosition(cat.x, cat.y - 16.f);
        body.setFillColor(sf::Color(10, 8, 20));
        win_.draw(body);
        sf::CircleShape head(12.f, 20);
        head.setOrigin(12.f, 12.f);
        head.setPosition(cat.x - 16.f, cat.y - 34.f);
        head.setFillColor(sf::Color(10, 8, 20));
        win_.draw(head);
        for (int e = 0; e < 2; ++e) { sf::ConvexShape ear(3); ear.setPoint(0, cat + sf::Vector2f(-26.f + 12.f * (float)e, -40.f)); ear.setPoint(1, cat + sf::Vector2f(-22.f + 12.f * (float)e, -52.f)); ear.setPoint(2, cat + sf::Vector2f(-16.f + 12.f * (float)e, -42.f)); ear.setFillColor(sf::Color(10, 8, 20)); win_.draw(ear); }
        bool cb = std::fmod(time_, 5.0) > 4.8;
        for (int e = 0; e < 2; ++e) { sf::RectangleShape eye(sf::Vector2f(4.f, cb ? 1.f : 4.f)); eye.setPosition(cat.x - 22.f + 9.f * (float)e, cat.y - 36.f); eye.setFillColor(sf::Color(120, 255, 160)); win_.draw(eye); }
    }
    // ---- the header chips ----
    {
        float cy = 90.f;
        sf::FloatRect a(cx - 270.f, cy - 18.f, 250.f, 36.f), b(cx + 20.f, cy - 18.f, 250.f, 36.f);
        drawRoundRect(win_, a, 14.f, sf::Color(20, 16, 52, 235), Theme::Ink(), 3.f);
        drawRoundRect(win_, b, 14.f, sf::Color(20, 16, 52, 235), Theme::Ink(), 3.f);
        drawStar(win_, sf::Vector2f(a.left + 34.f, cy), 14.f, Theme::Gold());
        drawInkText(win_, fonts_.ui(), "Stars: " + std::to_string(save_.starsAvailable()), a.left + 60.f, cy - 14.f, 20, Theme::Gold(), 2.f);
        gemIcon(win_, sf::Vector2f(b.left + 34.f, cy), 13.f);
        drawInkText(win_, fonts_.ui(), "Gems: " + std::to_string(save_.gems()), b.left + 60.f, cy - 14.f, 20, sf::Color(255, 150, 190), 2.f);
        drawText(win_, fonts_.regular, "1 gem for every star you win. Spending never lowers your campaign stars.", cx, 114.f, 13, Theme::Dim(), true);
    }
    // ---- the glass display cases ----
    for (int item = 0; item < ShopItem::Count; ++item) {
        sf::FloatRect r = shopCard(item);
        float hv = shopHover_[item];
        bool owned = save_.owns(item);
        float en = clamp01((float)((t - 0.12 * item) / 0.5));
        r.top += (1.f - easeOutBack(en)) * 90.f - 6.f * hv;
        if (owned) drawGlow(win_, r, 12.f, Theme::Gold(), 0.3f + 0.12f * (float)std::sin(time_ * 3.0));
        if (hv > 0.02f) drawGlow(win_, r, 14.f, Theme::Gold(), 0.5f * hv);
        drawRoundRect(win_, r, 16.f, sf::Color(16, 14, 48, 218), Theme::Ink(), 4.f);
        drawRoundRect(win_, sf::FloatRect(r.left + 6.f, r.top + 6.f, r.width - 12.f, r.height - 12.f), 10.f, sf::Color::Transparent, withAlpha(Theme::Gold(), 0.45f), 2.f);
        {   // glass: two soft diagonal reflections that drift
            ViewClip clip(win_, r);
            float drift = (float)std::fmod(time_ * 24.0 + (double)item * 90.0, 500.0);
            for (int k = 0; k < 2; ++k) {
                sf::ConvexShape gl(4);
                float x0 = r.left - 100.f + drift + (float)k * 60.f;
                gl.setPoint(0, sf::Vector2f(x0, r.top + r.height)); gl.setPoint(1, sf::Vector2f(x0 + 22.f, r.top + r.height));
                gl.setPoint(2, sf::Vector2f(x0 + 142.f, r.top)); gl.setPoint(3, sf::Vector2f(x0 + 120.f, r.top));
                gl.setFillColor(sf::Color(255, 255, 255, k == 0 ? 14 : 8));
                win_.draw(gl);
            }
        }
        drawInkText(win_, fonts_.ui(), itemTitle(item), r.left + r.width / 2.f, r.top + 18.f, 26, Theme::Gold(), 3.f, true);
        drawText(win_, fonts_.regular, SaveManager::paysInStars(item) ? "Costs stars" : "Costs gems", r.left + r.width / 2.f, r.top + 52.f, 14, Theme::Dim(), true);
        if (!owned) {                                                                       // a price tag hangs from the corner and swings a little
            float sw = 3.f * (float)std::sin(time_ * 1.8 + (double)item);
            sf::Transform tg;
            tg.translate(r.left + r.width - 46.f, r.top + 4.f).rotate(sw);
            sf::RenderStates rs(tg);
            sf::ConvexShape tag(5);
            tag.setPoint(0, sf::Vector2f(-26.f, 12.f)); tag.setPoint(1, sf::Vector2f(0.f, 0.f)); tag.setPoint(2, sf::Vector2f(26.f, 12.f)); tag.setPoint(3, sf::Vector2f(26.f, 52.f)); tag.setPoint(4, sf::Vector2f(-26.f, 52.f));
            tag.setFillColor(sf::Color(250, 244, 222));
            tag.setOutlineThickness(3.f);
            tag.setOutlineColor(Theme::Ink());
            win_.draw(tag, rs);
            sf::CircleShape hole(3.f, 8);
            hole.setOrigin(3.f, 3.f);
            hole.setPosition(0.f, 12.f);
            hole.setFillColor(sf::Color(40, 30, 50));
            win_.draw(hole, rs);
            sf::Text pt;
            pt.setFont(fonts_.ui());
            pt.setString(std::to_string(SaveManager::price(item)));
            pt.setCharacterSize(20);
            pt.setFillColor(sf::Color(60, 36, 12));
            sf::FloatRect pb = pt.getLocalBounds();
            pt.setOrigin(pb.left + pb.width / 2.f, 0.f);
            pt.setPosition(0.f, 18.f);
            win_.draw(pt, rs);
            sf::Text pu;
            pu.setFont(fonts_.regular);
            pu.setString(SaveManager::paysInStars(item) ? "stars" : "gems");
            pu.setCharacterSize(11);
            pu.setFillColor(sf::Color(120, 80, 40));
            sf::FloatRect ub = pu.getLocalBounds();
            pu.setOrigin(ub.left + ub.width / 2.f, 0.f);
            pu.setPosition(0.f, 38.f);
            win_.draw(pu, rs);
        }
        sf::FloatRect pv(r.left + 20.f, r.top + 76.f, r.width - 40.f, 166.f);
        drawRoundRect(win_, pv, 12.f, sf::Color(14, 10, 36, 245), Theme::Ink(), 3.f);
        sf::Vector2f c(pv.left + pv.width / 2.f, pv.top + pv.height / 2.f);
        if (item == ShopItem::CityPass) {
            float open = owned ? 1.f : 0.5f + 0.5f * (float)std::sin(time_ * 2.0);
            open += (1.f - open) * hv;
            drawGlow(win_, sf::FloatRect(c.x - 50.f, c.y - 50.f, 100.f, 100.f), 50.f, Theme::Gold(), 0.35f);
            Ui::padlock(win_, sf::Vector2f(c.x, c.y + 8.f), 2.0f, open, false);
        } else if (item == ShopItem::Outfit) {
            int shown = owned ? save_.outfit() : 1 + ((int)(time_ / 1.4)) % 3;
            Characters::robber(win_, sf::Vector2f(c.x, pv.top + pv.height - 20.f - 10.f * hv * std::fabs((float)std::sin(time_ * 7.0))), 1.55f + 0.12f * hv, time_,
                               hv > 0.5f ? RobberPose::Cheer : RobberPose::Walk, 1, shown);
        } else {
            int shown = owned ? save_.torch() : 1 + ((int)(time_ / 1.4)) % 4;
            float ts = 1.4f + 0.25f * hv;
            Dungeon::torch(win_, sf::Vector2f(c.x - 62.f, c.y + 24.f), ts, time_, 0.f, shown);
            Dungeon::torch(win_, sf::Vector2f(c.x + 62.f, c.y + 24.f), ts, time_, 2.f, shown);
        }
        List<std::string> lines = wrapText(fonts_.regular, itemText(item), 15, r.width - 56.f);
        for (size_t k = 0; k < lines.size() && k < 4; ++k) drawText(win_, fonts_.regular, lines[k], r.left + r.width / 2.f, r.top + 258.f + 20.f * (float)k, 15, Theme::Text(), true);
        if (item != ShopItem::CityPass) {
            int n = item == ShopItem::Outfit ? ShopItem::OutfitStyles : ShopItem::TorchStyles;
            int equipped = item == ShopItem::Outfit ? save_.outfit() : save_.torch();
            int hover = -1;
            for (int k = 0; k < n; ++k) { sf::Vector2f sc = shopSwatch(item, k); float dx = mouse.x - sc.x, dy = mouse.y - sc.y; if (dx * dx + dy * dy < 22.f * 22.f) hover = k; }
            for (int k = 0; k < n; ++k) {
                sf::Vector2f sc = shopSwatch(item, k);
                sc.y += r.top - shopCard(item).top;
                bool sel = owned ? k == equipped : k == 0;
                sf::CircleShape ring(20.f + (hover == k ? 3.f : 0.f), 24);
                ring.setOrigin(ring.getRadius(), ring.getRadius());
                ring.setPosition(sc);
                ring.setFillColor(item == ShopItem::Outfit ? outfitColor(k) : torchColor(k));
                ring.setOutlineThickness(sel ? 4.f : 3.f);
                ring.setOutlineColor(sel ? Theme::Gold() : Theme::Ink());
                win_.draw(ring);
                if (!owned && k > 0) {
                    sf::CircleShape dm(20.f, 24);
                    dm.setOrigin(20.f, 20.f);
                    dm.setPosition(sc);
                    dm.setFillColor(sf::Color(30, 24, 50, 150));
                    win_.draw(dm);
                    Ui::padlock(win_, sc, 0.42f, 0.f, true);
                }
                if (sel && owned) drawText(win_, fonts_.symbols, "\xE2\x9C\x93", sc.x, sc.y - 12.f, 18, Theme::Ink(), true);        // a check mark: colour is never the only signal
            }
            int nameIdx = hover >= 0 ? hover : (owned ? equipped : 0);
            drawInkText(win_, fonts_.ui(), (item == ShopItem::Outfit ? "Outfit: " + outfitName(nameIdx) : "Torch: " + torchName(nameIdx)), r.left + r.width / 2.f, r.top + 396.f, 16, Theme::Text(), 2.f, true);
        } else {
            drawInkText(win_, fonts_.ui(), owned ? "Permanent: saved with your progress" : "One purchase, valid forever", r.left + r.width / 2.f, r.top + 360.f, 15, owned ? Theme::Ok() : Theme::Dim(), 2.f, true);
        }
        if (owned) drawInkText(win_, fonts_.symbols, "\xE2\x9C\x93  OWNED", r.left + r.width / 2.f, r.top + r.height - 60.f, 24, Theme::Ok(), 3.f, true);
        if (coinAge_ < 1.4 && coinCard_ == item)
            for (int k = 0; k < 12; ++k) {
                float ph = (float)std::fmod(coinAge_ * 0.9 + hash01(k) * 0.6, 1.0);
                Cartoon::coin(win_, fonts_.ui(), sf::Vector2f(r.left + 30.f + hash01(k + 30) * (r.width - 60.f), r.top + 40.f + ph * 300.f), 9.f, (float)(time_ * 6.0 + k), (1.f - ph) * (float)minOf(1.0, (1.4 - coinAge_) * 2.0));
            }
    }
    drawButtons(mouse);
    // the fence's comment: a speech bubble from his corner after every purchase attempt
    if (shopToastAge_ < 3.0) {
        float a = (float)minOf(1.0, (3.0 - shopToastAge_) * 2.0), k = easeOutBack(clamp01((float)(shopToastAge_ / 0.3)));
        std::string line = shopToastOk_ ? "Pleasure doing business..." : "Come back with more.";
        float bw = textWidth(fonts_.ui(), line, 17) + 36.f;
        sf::FloatRect bub(1130.f - bw * k, 20.f, bw * k, 40.f);
        if (k > 0.5f) {
            drawRoundRect(win_, sf::FloatRect(bub.left + 4.f, bub.top + 5.f, bub.width, bub.height), 14.f, sf::Color(0, 0, 0, (sf::Uint8)(100.f * a)), sf::Color::Transparent);
            drawRoundRect(win_, bub, 14.f, sf::Color(252, 248, 236, (sf::Uint8)(255.f * a)), withAlpha(Theme::Ink(), a), 4.f);
            sf::ConvexShape tail(3);
            tail.setPoint(0, sf::Vector2f(bub.left + bub.width - 2.f, bub.top + 12.f)); tail.setPoint(1, sf::Vector2f(bub.left + bub.width - 2.f, bub.top + 28.f)); tail.setPoint(2, sf::Vector2f(bub.left + bub.width + 30.f, bub.top + 40.f));
            tail.setFillColor(sf::Color(252, 248, 236, (sf::Uint8)(255.f * a)));
            tail.setOutlineThickness(4.f);
            tail.setOutlineColor(withAlpha(Theme::Ink(), a));
            win_.draw(tail);
            drawText(win_, fonts_.ui(), line, bub.left + bub.width / 2.f, bub.top + 8.f, 17, withAlpha(sf::Color(40, 30, 56), a), true);
        }
    }
}

// ---- the pursuit strip: Bob runs along a little road, a police cruiser chases him; the gap shrinks as the heat fills (a second heat cue besides the bar)
void App::drawPursuit(sf::FloatRect r) {
    if (!level_) return;
    const ScoreState& sc = level_->score;
    float frac = sc.capacity > 0 ? (float)sc.heat / (float)sc.capacity : 1.f;
    if (frac > 1.f) frac = 1.f;
    drawRoundRect(win_, r, 8.f, sf::Color(20, 18, 40, 220), Theme::Ink(), 2.f);
    sf::RectangleShape road(sf::Vector2f(r.width - 8.f, 5.f));
    road.setPosition(r.left + 4.f, r.top + r.height - 9.f);
    road.setFillColor(sf::Color(70, 70, 86));
    win_.draw(road);
    for (int i = 0; i < 8; ++i) {                                                                 // lane dashes slide past: the chase is on
        float dx = (float)std::fmod((double)i * 22.0 - time_ * 40.0 + 400.0, 176.0);
        if (dx > r.width - 16.f) continue;
        sf::RectangleShape d(sf::Vector2f(10.f, 2.f));
        d.setPosition(r.left + 6.f + dx, r.top + r.height - 7.5f);
        d.setFillColor(sf::Color(220, 200, 90));
        win_.draw(d);
    }
    float bobX = r.left + r.width - 26.f;
    float carX = r.left + 26.f + (bobX - r.left - 26.f - 46.f) * frac;                          // empty meter: far behind; full: on Bob's heels
    const bool lost = level_->status == LevelStatus::Lost;
    if (lost) carX = bobX - 40.f;
    Characters::robber(win_, sf::Vector2f(bobX, r.top + r.height - 6.f), 0.55f, time_, lost ? RobberPose::Busted : RobberPose::Walk, 1, save_.outfit());
    sf::RectangleShape body(sf::Vector2f(34.f, 11.f));
    body.setOrigin(17.f, 11.f);
    body.setPosition(carX, r.top + r.height - 11.f);
    body.setFillColor(sf::Color(236, 238, 246));
    body.setOutlineThickness(1.5f);
    body.setOutlineColor(Theme::Ink());
    win_.draw(body);
    sf::RectangleShape stripe(sf::Vector2f(34.f, 3.f));
    stripe.setOrigin(17.f, 0.f);
    stripe.setPosition(carX, r.top + r.height - 8.f);
    stripe.setFillColor(sf::Color(40, 70, 170));
    win_.draw(stripe);
    bool red = std::fmod(time_, 0.4) < 0.2;
    for (int i = 0; i < 2; ++i) {
        sf::RectangleShape l(sf::Vector2f(7.f, 4.f));
        l.setPosition(carX - 9.f + 11.f * (float)i, r.top + r.height - 16.f);
        l.setFillColor((i == 0) == red ? (i == 0 ? sf::Color(255, 60, 60) : sf::Color(90, 170, 255)) : sf::Color(60, 50, 70));
        win_.draw(l);
    }
}
