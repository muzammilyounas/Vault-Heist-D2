// Story intro: five comic-style panels shown the first time the player starts any mode (Campaign, Endless, Sandbox) in a session.
// Original story and art (everything is drawn from SFML shapes plus the CC0 Kenney "Retro Textures Fantasy" tiles in assets/kenney/).
// Layout: black caption bar on top with typed text, a sepia hatched panel below, SKIP in the bottom-right corner.
// Click / Space / Right = next (first completes the typing), Esc or SKIP = leave the intro. No STL containers, no enums.
#include "../core/Algo.h"
#include "../core/Box.h"
#include "App.h"
#include "Cartoon.h"
#include "Characters.h"
#include <cmath>
#include "Theme.h"
#include "Widgets.h"

namespace {

struct IntroText {
    static const char* line(int i) {
        switch (i) {
            case 0: return "A BANK WITH A VAULT NOBODY COULD CRACK!";
            case 1: return "ITS ROOMS GREW LIKE A TREE, BRANCH BY BRANCH!";
            case 2: return "AND IT NEVER SAT STILL. IT TWISTED AND ROTATED!";
            case 3: return "ONLY A SHARP MIND COULD READ ITS TREES AND HEAPS!";
            default: return "...SO THE THIEF GRABBED HIS SACK TO BEGIN THE HEIST!";
        }
    }
    static constexpr int kPanels = 5;
};

struct IntroTiming {
    static constexpr double kFadeIn = 0.7, kFadeOut = 0.7, kTypeStart = 0.6, kCharsPerSec = 30.0, kHoldAfter = 1.6;   // seconds
};

// Kenney tiles used by the panels (all optional: a missing file just leaves that texture empty)
struct Tiles {
    sf::Texture wall, brick, banner, stone, floor, planks, blue, gate, door, window, arch, cross, grate, trim;
    void load(const std::string& dir) {
        const std::string d = dir + "/kenney/";
        sf::Texture* all[14] = {&wall, &brick, &banner, &stone, &floor, &planks, &blue, &gate, &door, &window, &arch, &cross, &grate, &trim};
        const char* names[14] = {"wall_brick_stone_center", "wall_brick_small_stone", "wall_brick_stone_center_banner", "wall_stone",
                                 "floor_stone_pattern", "floor_wood_planks_wide", "floor_tiles_blue_large", "door_metal_gate_lock",
                                 "door_wood_handle", "window_square_metal", "window_tall_rounded_lit", "timber_square_planks_cross",
                                 "floor_stone_grate", "floor_stone_trimsheet"};
        for (int i = 0; i < 14; ++i) {
            if (all[i]->loadFromFile(d + names[i] + ".png")) {
                all[i]->setRepeated(true);
                all[i]->setSmooth(false);
            }
        }
    }
};

class IntroScreen : public Screen {
public:
    const char* pageName() const override { return "Intro"; }
private:
public:
    IntroScreen(App& a, Box<Screen> target) : Screen(a), target_(mv(target)) { tiles_.load(app.assetDir); }

    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) finish();
            else if (e.key.code == sf::Keyboard::Space || e.key.code == sf::Keyboard::Right || e.key.code == sf::Keyboard::Return) advance();
        }
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (skipRect().contains(app.mouse)) finish();
            else advance();
        }
    }

    void update(double dt) override {
        age_ += dt;
        total_ += dt;
        if (panel_ == 4 && !clunked_ && age_ >= 0.8) { clunked_ = true; app.sfx(Sfx::Clunk); }      // the vault door unlocks
        int typed = typedChars();
        if (typed > lastTyped_) {                         // a soft tick for every few letters
            if (typed / 3 != lastTyped_ / 3) app.sfx(Sfx::Type);
            lastTyped_ = typed;
        }
        if (age_ >= panelLength()) next();
    }

    bool showBank() const override { return false; }
    float backdropDim() const override { return 1.f; }

    void draw(sf::RenderWindow& w) override {
        sf::Vector2f sz = app.size();
        w.clear(sf::Color(8, 6, 6));
        const float bar = 104.f, foot = 72.f;
        sf::FloatRect panel(0.f, bar, sz.x, sz.y - bar - foot);
        drawPanelArt(w, panel);
        drawCaption(w, sz.x, bar);
        // black footer with a big cream SKIP in the corner
        sf::FloatRect sk = skipRect();
        bool hot = sk.contains(app.mouse);
        drawRole(w, app.fonts, TypeRole::Victory, "SKIP", sk.left + sk.width / 2.f, sk.top + 4.f, 44, true, hot ? sf::Color(255, 244, 200) : sf::Color(228, 216, 176));
        for (int i = 0; i < IntroText::kPanels; ++i) {                          // progress dots, bottom left
            sf::CircleShape d(i == panel_ ? 6.f : 4.f);
            d.setOrigin(d.getRadius(), d.getRadius());
            d.setPosition(40.f + (float)i * 22.f, sz.y - foot / 2.f);
            d.setFillColor(i == panel_ ? sf::Color(228, 216, 176) : sf::Color(120, 110, 90));
            w.draw(d);
        }
        // fade to / from black
        float a = 0.f;
        if (age_ < IntroTiming::kFadeIn) a = 1.f - (float)(age_ / IntroTiming::kFadeIn);
        else if (age_ > panelLength() - IntroTiming::kFadeOut) a = (float)((age_ - (panelLength() - IntroTiming::kFadeOut)) / IntroTiming::kFadeOut);
        if (leaving_) a = 1.f;
        if (a > 0.f) {
            sf::RectangleShape black(sz);
            black.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(255.f * clamp01(a))));
            w.draw(black);
        }
    }

private:
    Box<Screen> target_;
    Tiles tiles_;
    sf::RenderTexture rt_;                 // the panel is drawn here, then graded to sepia by a shader
    sf::Shader sepia_;
    bool shaderOk_ = false, shaderTried_ = false;
    int panel_ = 0;
    double age_ = 0, total_ = 0;
    int lastTyped_ = 0;
    bool clunked_ = false;
    bool leaving_ = false;

    sf::FloatRect skipRect() const { return sf::FloatRect(app.size().x - 200.f, app.size().y - 70.f, 170.f, 64.f); }
    std::string full() const { return IntroText::line(panel_); }
    int typedChars() const {
        double t = age_ - IntroTiming::kTypeStart;
        if (t <= 0.0) return 0;
        int n = (int)(t * IntroTiming::kCharsPerSec);
        int len = (int)full().size();
        return n > len ? len : n;
    }
    double typingTime() const { return IntroTiming::kTypeStart + (double)full().size() / IntroTiming::kCharsPerSec; }
    double panelLength() const { return typingTime() + IntroTiming::kHoldAfter + IntroTiming::kFadeOut; }

    void advance() {
        if (typedChars() < (int)full().size() && age_ > IntroTiming::kFadeIn) { age_ = typingTime(); return; }   // first click finishes the typing
        if (age_ < IntroTiming::kFadeIn) return;
        if (age_ < panelLength() - IntroTiming::kFadeOut) age_ = panelLength() - IntroTiming::kFadeOut;                         // then start the fade-out
    }
    void next() {
        if (panel_ + 1 >= IntroText::kPanels) { finish(); return; }     // the last panel stays on screen while the next page appears
        ++panel_;
        age_ = 0;
        lastTyped_ = 0;
        app.sfx(Sfx::Whoosh);
    }
    void finish() {
        if (leaving_) return;
        leaving_ = true;
        app.sfx(Sfx::Click);
        app.switchTo(mv(target_));
    }

    // ---- caption bar (white chunky capitals on black, typed letter by letter) --------------------------------------------
    void drawCaption(sf::RenderWindow& w, float W, float bar) {
        sf::RectangleShape b(sf::Vector2f(W, bar));
        b.setFillColor(sf::Color(14, 10, 10));
        w.draw(b);
        const unsigned size = 34;
        const sf::Font& f = app.fonts.victory();
        const sf::Color ink(240, 234, 244);
        List<std::string> lines = wrapText(f, full(), size, W - 160.f);
        int shown = typedChars();
        int used = 0;
        float lineH = (float)size + 6.f;
        float y0 = (bar - lineH * (float)lines.size()) / 2.f - 2.f;
        for (size_t i = 0; i < lines.size(); ++i) {
            int len = (int)lines[i].size();
            int take = shown - used > len ? len : (shown - used > 0 ? shown - used : 0);
            used += len + 1;
            if (take <= 0) break;
            std::string part = lines[i].substr(0, (size_t)take);
            float tw = textWidth(f, lines[i], size);
            float x = W / 2.f - tw / 2.f;
            drawText(w, f, part, x, y0 + (float)i * lineH, size, ink, false);
            if (take < (int)full().size() && ((int)(total_ * 2.5) % 2 == 0) && take < len + 1 && shown - used < 0) {   // typing cursor
                float cw = textWidth(f, part, size);
                sf::RectangleShape cur(sf::Vector2f(4.f, (float)size));
                cur.setPosition(x + cw + 4.f, y0 + (float)i * lineH + 8.f);
                cur.setFillColor(ink);
                w.draw(cur);
            }
        }
    }

    // ---- texture helpers -------------------------------------------------------------------------------------------------
    void tile(sf::RenderTarget& t, const sf::Texture& tex, sf::FloatRect r, float scale, sf::Color tint = sf::Color::White) {
        if (tex.getSize().x == 0) return;
        sf::Sprite s(tex);
        s.setTextureRect(sf::IntRect(0, 0, (int)(r.width / scale) + 1, (int)(r.height / scale) + 1));
        s.setScale(scale, scale);
        s.setPosition(r.left, r.top);
        s.setColor(tint);
        t.draw(s);
    }
    void sprite(sf::RenderTarget& t, const sf::Texture& tex, sf::Vector2f topLeft, float scale, sf::Color tint = sf::Color::White) {
        if (tex.getSize().x == 0) return;
        sf::Sprite s(tex);
        s.setScale(scale, scale);
        s.setPosition(topLeft);
        s.setColor(tint);
        t.draw(s);
    }
    static sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float k) { return sf::Vector2f(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k); }
    static float smooth(float k) { k = clamp01(k); return k * k * (3.f - 2.f * k); }

    void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) {
        sf::Vector2f d = b - a;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 0.5f) return;
        sf::RectangleShape r(sf::Vector2f(len, th));
        r.setOrigin(0.f, th / 2.f);
        r.setPosition(a);
        r.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
        r.setFillColor(c);
        t.draw(r);
    }
    void node(sf::RenderTarget& t, sf::Vector2f c, float r, const std::string& v, sf::Color fill, float alpha = 1.f) {
        sf::CircleShape sh(r);
        sh.setOrigin(r, r);
        sh.setPosition(c);
        sh.setFillColor(withAlpha(fill, alpha));
        sh.setOutlineThickness(4.f);
        sh.setOutlineColor(withAlpha(Theme::Ink(), alpha));
        t.draw(sh);
        drawText(t, app.fonts.hud(), v, c.x, c.y - r * 0.62f, (unsigned)(r * 1.1f), withAlpha(Theme::Ink(), alpha), true);
    }

    // ---- the five panels: drawn in greys, then graded to a sepia comic look by a shader ---------------------------------------
    static const char* sepiaFragment() {
        return "uniform sampler2D texture; uniform float glow;"
               "void main(){ vec4 c = texture2D(texture, gl_TexCoord[0].xy);"
               "float g = dot(c.rgb, vec3(0.30, 0.59, 0.11)); g = clamp((g - 0.06) * 1.12, 0.0, 1.0);"
               "vec3 dark = vec3(0.13, 0.10, 0.07); vec3 light = vec3(0.92, 0.88, 0.70);"
               "vec3 col = mix(dark, light, g);"
               "vec3 gold = mix(vec3(1.0, 0.80, 0.12), vec3(1.0, 0.95, 0.55), smoothstep(0.90, 1.0, g));"   // bright light turns golden yellow
               "col = mix(col, gold, glow * smoothstep(0.40, 0.85, g));"
               "gl_FragColor = vec4(col, c.a) * gl_Color; }";
    }

    void drawPanelArt(sf::RenderWindow& w, sf::FloatRect r) {
        if (!shaderTried_) {
            shaderTried_ = true;
            shaderOk_ = sf::Shader::isAvailable() && sepia_.loadFromMemory(sepiaFragment(), sf::Shader::Fragment);
        }
        sf::Vector2u want((unsigned)r.width, (unsigned)r.height);
        if (rt_.getSize() != want && !rt_.create(want.x, want.y)) return;
        rt_.clear(sf::Color(232, 232, 232));
        rt_.setView(rt_.getDefaultView());
        sf::FloatRect r0(0.f, 0.f, r.width, r.height);
        float p = (float)age_;
        switch (panel_) {
            case 0: art0(rt_, r0, p); break;
            case 1: art1(rt_, r0, p); break;
            case 2: art2(rt_, r0, p); break;
            case 3: art3(rt_, r0, p); break;
            default: art4(rt_, r0, p); break;
        }
        rt_.display();
        sf::Sprite sp(rt_.getTexture());
        sp.setPosition(r.left, r.top);
        if (shaderOk_) {
            sepia_.setUniform("texture", sf::Shader::CurrentTexture);
            sepia_.setUniform("glow", panel_ == 4 ? smooth((p - 0.8f) / 1.2f) : 0.f);          // the vault light on the last slide is yellow
            w.draw(sp, &sepia_);
        }
        else { sp.setColor(sf::Color(236, 214, 160)); w.draw(sp); }
        // fine diagonal hatching over the whole panel, heavier towards the edges, like the ink shading of a comic page
        sf::View old = w.getView();
        sf::Vector2u ws = w.getSize();
        sf::View v(r);
        v.setViewport(sf::FloatRect(r.left / (float)ws.x, r.top / (float)ws.y, r.width / (float)ws.x, r.height / (float)ws.y));
        w.setView(v);
        sf::VertexArray hatch(sf::Lines);
        for (float x = -r.height; x < r.width; x += 6.f) {
            float edge = std::fabs((x + r.height / 2.f) / (r.width + r.height) - 0.5f) * 2.f;
            sf::Uint8 al = (sf::Uint8)(22.f + 40.f * edge * edge);
            hatch.append(sf::Vertex(sf::Vector2f(r.left + x, r.top + r.height), sf::Color(50, 36, 18, al)));
            hatch.append(sf::Vertex(sf::Vector2f(r.left + x + r.height * 0.7f, r.top), sf::Color(50, 36, 18, al)));
        }
        w.draw(hatch);
        for (int i = 0; i < 6; ++i) {                                         // soft dark corners
            sf::RectangleShape fr(sf::Vector2f(r.width - 2.f * (float)i * 12.f, r.height - 2.f * (float)i * 12.f));
            fr.setPosition(r.left + (float)i * 12.f, r.top + (float)i * 12.f);
            fr.setFillColor(sf::Color::Transparent);
            fr.setOutlineThickness(-12.f);
            fr.setOutlineColor(sf::Color(30, 18, 6, (sf::Uint8)(46 - i * 7)));
            w.draw(fr);
        }
        w.setView(old);
    }

    // light wash over a texture so line art stays readable
    static void wash(sf::RenderTarget& t, sf::FloatRect r, sf::Uint8 a) {
        sf::RectangleShape s(sf::Vector2f(r.width, r.height));
        s.setPosition(r.left, r.top);
        s.setFillColor(sf::Color(244, 244, 244, a));
        t.draw(s);
    }
    static sf::Color inkc() { return sf::Color(28, 22, 20); }

    void vaultDoor(sf::RenderTarget& t, sf::Vector2f c, float R, float spin, float open) {
        sf::CircleShape back(R + 14.f, 60);
        back.setOrigin(R + 14.f, R + 14.f); back.setPosition(c);
        back.setFillColor(sf::Color(250, 250, 250)); back.setOutlineThickness(8.f); back.setOutlineColor(inkc());
        t.draw(back);
        if (open > 0.05f) {                                                   // glowing treasure room
            sf::CircleShape in(R, 60);
            in.setOrigin(R, R); in.setPosition(c);
            in.setFillColor(sf::Color(255, 255, 255));
            t.draw(in);
        }
        float dw = 1.f - 0.9f * open;
        sf::CircleShape door(R, 60);
        door.setOrigin(R, R); door.setPosition(c.x - R * (1.f - dw), c.y); door.setScale(dw, 1.f);
        door.setFillColor(sf::Color(150, 150, 150)); door.setOutlineThickness(8.f); door.setOutlineColor(inkc());
        t.draw(door);
        if (dw < 0.25f) return;
        sf::CircleShape face(R * 0.72f, 50);
        face.setOrigin(R * 0.72f, R * 0.72f); face.setPosition(c.x - R * (1.f - dw), c.y); face.setScale(dw, 1.f);
        face.setFillColor(sf::Color(196, 196, 196)); face.setOutlineThickness(5.f); face.setOutlineColor(inkc());
        t.draw(face);
        for (int i = 0; i < 12; ++i) {
            float a = (float)i * 30.f * 3.14159f / 180.f;
            sf::CircleShape bolt(8.f, 12);
            bolt.setOrigin(8.f, 8.f);
            bolt.setPosition(c.x - R * (1.f - dw) + dw * (R - 22.f) * std::cos(a), c.y + (R - 22.f) * std::sin(a));
            bolt.setFillColor(inkc()); t.draw(bolt);
        }
        for (int i = 0; i < 6; ++i) {
            sf::RectangleShape sp(sf::Vector2f(R * 0.62f * dw, 14.f));
            sp.setOrigin(0.f, 7.f); sp.setPosition(c.x - R * (1.f - dw), c.y);
            sp.setRotation(spin + (float)i * 60.f);
            sp.setFillColor(inkc()); t.draw(sp);
        }
        sf::CircleShape hub(R * 0.12f, 24);
        hub.setOrigin(R * 0.12f, R * 0.12f); hub.setPosition(c.x - R * (1.f - dw), c.y);
        hub.setFillColor(sf::Color(250, 250, 250)); hub.setOutlineThickness(5.f); hub.setOutlineColor(inkc());
        t.draw(hub);
    }

    // a sheet of paper pinned to the wall by two clothes-pegs
    void sheet(sf::RenderTarget& t, sf::FloatRect r, float k) {
        if (k <= 0.f) return;
        float s = 0.7f + 0.3f * easeOutBack(k);
        sf::Vector2f c(r.left + r.width / 2.f, r.top + r.height / 2.f);
        sf::RectangleShape sh(sf::Vector2f(r.width * s, r.height * s));
        sh.setOrigin(r.width * s / 2.f, r.height * s / 2.f); sh.setPosition(c.x + 6.f, c.y + 8.f);
        sh.setFillColor(sf::Color(120, 120, 120, 150)); t.draw(sh);
        sh.setPosition(c); sh.setFillColor(sf::Color(252, 252, 252)); sh.setOutlineThickness(5.f); sh.setOutlineColor(inkc());
        t.draw(sh);
        for (int i = 0; i < 2; ++i) {
            sf::RectangleShape peg(sf::Vector2f(16.f, 34.f));
            peg.setOrigin(8.f, 22.f); peg.setPosition(c.x + (i == 0 ? -1.f : 1.f) * r.width * s * 0.28f, c.y - r.height * s / 2.f + 10.f);
            peg.setFillColor(sf::Color(190, 190, 190)); peg.setOutlineThickness(3.f); peg.setOutlineColor(inkc());
            t.draw(peg);
        }
    }
    void miniTree(sf::RenderTarget& t, sf::Vector2f c, float sc, int kind) {
        sf::Vector2f p[5];
        int n = 3;
        if (kind == 1) { p[0] = sf::Vector2f(0, -50); p[1] = sf::Vector2f(-55, 20); p[2] = sf::Vector2f(55, 20); }
        else { n = 5; p[0] = sf::Vector2f(0, -60); p[1] = sf::Vector2f(-55, -8); p[2] = sf::Vector2f(55, -8); p[3] = sf::Vector2f(-85, 48); p[4] = sf::Vector2f(-25, 48); }
        const int par[5] = {-1, 0, 0, 1, 1};
        for (int i = 1; i < n; ++i) line(t, c + p[par[i]] * sc, c + p[i] * sc, 5.f, inkc());
        for (int i = 0; i < n; ++i) {
            sf::CircleShape d(15.f * sc, 24);
            d.setOrigin(15.f * sc, 15.f * sc); d.setPosition(c + p[i] * sc);
            d.setFillColor(i == 0 ? sf::Color(170, 170, 170) : sf::Color(240, 240, 240));
            d.setOutlineThickness(4.f); d.setOutlineColor(inkc());
            t.draw(d);
        }
    }

    // 1: our thief gazes at an uncrackable vault door
    void art0(sf::RenderTarget& t, sf::FloatRect r, float p) {
        tile(t, tiles_.brick, r, 4.f);
        wash(t, r, 176);
        vaultDoor(t, sf::Vector2f(r.width * 0.66f, r.height * 0.5f), 220.f, p * 6.f, 0.f);
        float bob = 4.f * std::sin(p * 2.f);
        Characters::robber(t, sf::Vector2f(r.width * 0.2f, r.height - 24.f + bob), 4.2f, app.time(), RobberPose::Idle, 1, app.save.outfit());
    }

    // 2: the rooms of the vault grow like a tree
    void art1(sf::RenderTarget& t, sf::FloatRect r, float p) {
        tile(t, tiles_.brick, r, 4.f);
        wash(t, r, 168);
        float cx = r.width * 0.56f, top = 80.f, dx = 215.f, dy = 150.f;
        const int val[7] = {50, 30, 70, 20, 40, 60, 80};
        const int par[7] = {-1, 0, 0, 1, 1, 2, 2};
        sf::Vector2f pos[7];
        for (int i = 0; i < 7; ++i) {
            int lvl = i == 0 ? 0 : (i < 3 ? 1 : 2);
            float off = lvl == 0 ? 0.f : (lvl == 1 ? (i == 1 ? -dx : dx) : ((float)(i - 3) - 1.5f) * dx * 0.9f);
            pos[i] = sf::Vector2f(cx + off, top + (float)lvl * dy);
        }
        for (int i = 1; i < 7; ++i) {
            float k = smooth((p - 0.3f - 0.35f * (float)i) / 0.4f);
            if (k > 0.f) line(t, pos[par[i]], lerp(pos[par[i]], pos[i], k), 9.f, inkc());
        }
        for (int i = 0; i < 7; ++i) {
            float k = i == 0 ? smooth(p / 0.5f) : smooth((p - 0.05f - 0.35f * (float)i) / 0.4f);
            if (k <= 0.f) continue;
            node(t, pos[i], 42.f * (0.6f + 0.4f * easeOutBack(k)), std::to_string(val[i]), i == 0 ? sf::Color(170, 170, 170) : sf::Color(250, 250, 250), k);
        }
        Characters::robber(t, sf::Vector2f(170.f, r.height - 18.f), 3.4f, app.time(), RobberPose::Idle, 1, app.save.outfit());
    }

    // 3: a right rotation while an angry guard watches
    void art2(sf::RenderTarget& t, sf::FloatRect r, float p) {
        tile(t, tiles_.stone, r, 4.f);
        wash(t, r, 170);
        float cx = r.width * 0.5f, top = 70.f;
        sf::Vector2f a0(cx + 130.f, top), b0(cx, top + 150.f), c0(cx - 130.f, top + 300.f);
        sf::Vector2f a1(cx + 170.f, top + 150.f), b1(cx, top), c1(cx - 170.f, top + 150.f);
        float k = smooth((p - 1.2f) / 1.6f);
        sf::Vector2f A = lerp(a0, a1, k), B = lerp(b0, b1, k), C = lerp(c0, c1, k);
        line(t, A, B, 9.f, inkc());
        line(t, B, C, 9.f, inkc());
        node(t, C, 44.f, "10", sf::Color(250, 250, 250));
        node(t, B, 44.f, "20", sf::Color(170, 170, 170));
        node(t, A, 44.f, "30", sf::Color(250, 250, 250));
        for (int i = 0; i < 3; ++i) {                                        // swirl marks while it turns
            float a = (float)(p * 3.0 + i * 2.094);
            sf::CircleShape dot(7.f);
            dot.setOrigin(7.f, 7.f);
            dot.setPosition(B.x + 80.f * std::cos(a), B.y + 80.f * std::sin(a));
            dot.setFillColor(k > 0.f && k < 1.f ? inkc() : sf::Color(0, 0, 0, 0));
            t.draw(dot);
        }
        Characters::guard(t, sf::Vector2f(r.width - 190.f, r.height - 18.f), 3.4f, app.time(), GuardPose::Angry, -1);
        Characters::robber(t, sf::Vector2f(170.f, r.height - 18.f), 3.2f, app.time(), RobberPose::Walk, 1, app.save.outfit());
    }

    // 4: the thief studies pinned sheets: BST, AVL, heap and a blueprint (like a detective's wall)
    void art3(sf::RenderTarget& t, sf::FloatRect r, float p) {
        tile(t, tiles_.planks, r, 4.f);
        wash(t, r, 150);
        const float W = r.width;
        sheet(t, sf::FloatRect(W * 0.40f, 40.f, 250.f, 200.f), smooth((p - 0.2f) / 0.4f));
        sheet(t, sf::FloatRect(W * 0.62f, 70.f, 250.f, 200.f), smooth((p - 0.6f) / 0.4f));
        sheet(t, sf::FloatRect(W * 0.50f, 300.f, 250.f, 200.f), smooth((p - 1.0f) / 0.4f));
        sheet(t, sf::FloatRect(W * 0.73f, 330.f, 250.f, 200.f), smooth((p - 1.4f) / 0.4f));
        if (p > 0.5f) miniTree(t, sf::Vector2f(W * 0.40f + 125.f, 150.f), 1.2f, 0);
        if (p > 0.9f) miniTree(t, sf::Vector2f(W * 0.62f + 125.f, 180.f), 1.3f, 1);
        if (p > 1.3f) miniTree(t, sf::Vector2f(W * 0.50f + 125.f, 410.f), 1.2f, 0);
        if (p > 1.7f) {                                                      // blueprint of the vault
            float x = W * 0.73f + 40.f, y = 370.f;
            sf::RectangleShape box(sf::Vector2f(170.f, 100.f));
            box.setPosition(x, y); box.setFillColor(sf::Color(236, 236, 236)); box.setOutlineThickness(4.f); box.setOutlineColor(inkc());
            t.draw(box);
            sf::CircleShape c(30.f, 30);
            c.setOrigin(30.f, 30.f); c.setPosition(x + 85.f, y + 50.f); c.setFillColor(sf::Color(170, 170, 170)); c.setOutlineThickness(4.f); c.setOutlineColor(inkc());
            t.draw(c);
            line(t, sf::Vector2f(x + 10.f, y + 90.f), sf::Vector2f(x + 55.f, y + 60.f), 4.f, inkc());
        }
        Characters::robber(t, sf::Vector2f(250.f, r.height - 18.f), 4.2f, app.time(), RobberPose::Idle, 1, app.save.outfit());
    }

    // 5: the vault door swings open and a blaze of treasure light pours out (like opening a treasure chest)
    void art4(sf::RenderTarget& t, sf::FloatRect r, float p) {
        float cx = r.width * 0.64f, cy = r.height * 0.5f;
        float open = smooth((p - 0.8f) / 1.6f);
        sf::RectangleShape dark(sf::Vector2f(r.width, r.height));
        dark.setFillColor(sf::Color(78, 78, 78));
        t.draw(dark);
        vaultDoor(t, sf::Vector2f(cx, cy), 220.f, p * 6.f * (1.f - open), open);
        sf::Vector2f src(cx, cy);
        // long light beams fanning out of the opening, pulsing
        float pulse = 0.75f + 0.25f * std::sin(p * 5.f);
        for (int i = 0; i < 22; ++i) {
            float a = (float)(i * 360.0 / 22.0 + p * 7.0) * 3.14159f / 180.f;
            float wdt = (i % 2 == 0) ? 0.075f : 0.035f;
            float len = (i % 2 == 0) ? 1700.f : 1000.f;
            sf::ConvexShape ray(3);
            ray.setPoint(0, src);
            ray.setPoint(1, src + sf::Vector2f(len * std::cos(a - wdt), len * std::sin(a - wdt)));
            ray.setPoint(2, src + sf::Vector2f(len * std::cos(a + wdt), len * std::sin(a + wdt)));
            ray.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)(150.f * open * pulse)));
            t.draw(ray);
        }
        // bloom: stacked translucent discs, brightest at the opening
        for (int i = 0; i < 12; ++i) {
            float rad = 60.f + (float)i * 42.f;
            sf::CircleShape g(rad, 48);
            g.setOrigin(rad, rad); g.setPosition(src);
            g.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)((float)(12 - i) * 7.5f * open * pulse)));
            t.draw(g);
        }
        // treasure shooting up and out: coins and sparkle stars on arcs
        for (int i = 0; i < 20; ++i) {
            float ph = std::fmod(p * 0.45f + hash01(i) , 1.f);
            float ang = (-80.f + 160.f * hash01(i + 50) - 90.f) * 3.14159f / 180.f;
            float dist = 40.f + 520.f * ph;
            sf::Vector2f pos(src.x + dist * std::cos(ang), src.y + dist * std::sin(ang) + 260.f * ph * ph);
            float fade = open * (1.f - ph);
            if (fade <= 0.02f) continue;
            if (i % 3 == 0) drawStar(t, pos, 16.f + 10.f * hash01(i + 9), withAlpha(sf::Color(255, 255, 255), fade), p * 80.f + (float)i * 20.f);
            else {
                sf::CircleShape c(14.f);
                c.setOrigin(14.f, 14.f); c.setPosition(pos);
                c.setFillColor(sf::Color(250, 250, 250, (sf::Uint8)(255.f * fade))); c.setOutlineThickness(4.f);
                c.setOutlineColor(sf::Color(28, 22, 20, (sf::Uint8)(255.f * fade)));
                t.draw(c);
            }
        }
        for (int i = 0; i < 14; ++i) {                                         // heap of coins on the floor in the glow
            sf::CircleShape c(15.f);
            c.setOrigin(15.f, 15.f);
            c.setPosition(cx - 200.f + hash01(i + 40) * 400.f, r.height - 30.f - hash01(i + 7) * 28.f);
            c.setFillColor(sf::Color(250, 250, 250)); c.setOutlineThickness(4.f); c.setOutlineColor(inkc());
            if (open > 0.4f) t.draw(c);
        }
        Characters::robber(t, sf::Vector2f(r.width * 0.2f, r.height - 24.f), 4.2f, app.time(), open > 0.6f ? RobberPose::Cheer : RobberPose::Idle, 1, app.save.outfit());
    }
};

} // namespace

Box<Screen> App::makeIntro(Box<Screen> target) { return makeBox<IntroScreen>(*this, mv(target)); }
