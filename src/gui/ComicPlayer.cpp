#include "ComicPlayer.h"
#include <cmath>
#include "Sound.h"
#include "Theme.h"

namespace {
// "Ink" grading of the grey picture (the look of the comic intro of Deliverable 1): the greys become a sepia print, the tones are cut into a
// few flat cel levels, shadows get diagonal ink hatching, the paper has a little grain and the corners are darkened.  `size` = picture size in
// pixels, `glow` > 0 turns bright areas golden.
const char* sepiaFragment() {
    return "uniform sampler2D texture; uniform float glow; uniform vec2 size; uniform float film; uniform float tm; uniform float rewind; uniform float spot; uniform vec3 inkDark; uniform vec3 inkMid; uniform vec3 inkLight;"
           "float hash(vec2 p){ return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }"
           "void main(){ vec2 uv = gl_TexCoord[0].xy;"
           "if (rewind > 0.0) uv.x += (sin(uv.y * 70.0 + tm * 90.0) * 0.012 + step(0.965, hash(vec2(floor(uv.y * 36.0), floor(tm * 30.0)))) * 0.09) * rewind;"      // the tape rewinds: wobbling, torn lines
           "vec4 c = texture2D(texture, uv); vec2 px = uv * size;"
           "float g = dot(c.rgb, vec3(0.30, 0.59, 0.11));"
           "float q = floor(g * 6.0 + 0.5) / 6.0; g = mix(g, q, 0.65);"                       // flat cel levels
           "float stripe = step(0.55, fract((px.x + px.y) / 5.5));"                              // diagonal hatching lines
           "float shadow = smoothstep(0.58, 0.22, g);"
           "g -= shadow * stripe * 0.20;"
           "float stripe2 = step(0.82, fract((px.x + px.y) / 7.0));"                             // faint hatching over the whole page, stronger at the edges
           "vec2 dd = uv - vec2(0.5); float edgeK = smoothstep(0.25, 0.9, length(dd * vec2(1.15, 1.0)));"
           "g -= stripe2 * (0.045 + 0.20 * edgeK);"
           "g += (hash(floor(px / 2.0)) - 0.5) * 0.035;"                                        // paper grain
           "float vig = smoothstep(0.38, 0.95, length(dd * vec2(1.15, 1.0)));"
           "g *= 1.0 - 0.45 * vig;"
           "g = clamp((g - 0.04) * 1.10, 0.0, 1.0);"
           "if (film > 0.0) {"                                                                   // old film: flicker, vertical scratches, dust, heavier corners
           "  float fl = hash(vec2(floor(tm * 14.0), 3.0));"
           "  g *= 1.0 - film * 0.09 * fl;"
           "  float scr = step(0.9965, hash(vec2(floor(px.x / 2.0), floor(tm * 9.0))));"
           "  g = mix(g, 0.95, film * scr * 0.75);"
           "  float dust = step(0.99975, hash(floor(px / 5.0) + vec2(floor(tm * 12.0), 7.0)));"
           "  g = mix(g, 0.1, film * dust);"
           "  g *= 1.0 - film * 0.30 * vig;"
           "}"
           "vec3 col = g < 0.5 ? mix(inkDark, inkMid, g * 2.0) : mix(inkMid, inkLight, (g - 0.5) * 2.0);"         // a three-colour gradient map
           "float sat = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));"
           "col = mix(col, c.rgb * (0.55 + 0.45 * g), spot * smoothstep(0.10, 0.26, sat));"                          // spot colour: saturated pixels (Bob) keep their colour
           "vec3 gold = mix(vec3(1.0, 0.80, 0.12), vec3(1.0, 0.95, 0.55), smoothstep(0.90, 1.0, g));"
           "col = mix(col, gold, glow * smoothstep(0.40, 0.85, g));"
           "gl_FragColor = vec4(col, c.a) * gl_Color; }";
}
// The spotlight look of the act cutscenes: a bright oval in the middle, the rest falls away to cold, desaturated black; a little film grain.
const char* vignetteFragment() {
    return "uniform sampler2D texture; uniform vec2 size;"
           "float hash(vec2 p){ return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }"
           "void main(){ vec2 uv = gl_TexCoord[0].xy; vec4 c = texture2D(texture, uv); vec2 px = uv * size;"
           "vec2 d = (uv - vec2(0.5, 0.52)) * vec2(size.x / size.y, 1.0); float r = length(d);"
           "float light = 1.0 - smoothstep(0.34, 1.02, r);"
           "float g = dot(c.rgb, vec3(0.30, 0.59, 0.11));"
           "vec3 col = mix(vec3(g) * vec3(0.55, 0.64, 0.72), c.rgb, 0.30 + 0.70 * light);"
           "col *= mix(0.07, 1.0, light * light * (3.0 - 2.0 * light));"
           "col += (hash(floor(px / 2.0)) - 0.5) * 0.035;"
           "gl_FragColor = vec4(clamp(col, 0.0, 1.0), c.a) * gl_Color; }";
}
}  // namespace

const char* ComicPlayer::inkShaderSource() { return sepiaFragment(); }

void ComicPlayer::start(int kind, const List<std::string>& captions, int act) {
    kind_ = kind;
    act_ = act;
    captions_ = captions;
    running_ = captions_.size() > 0;
    leaving_ = false;
    finishedReported_ = false;
    dotOffset_ = 0;
    dotTotal_ = 0;
    dotPos_ = 0.f;
    panel_ = 0;
    age_ = 0.0;
    total_ = 0.0;
    leaveAge_ = 0.0;
    lastTyped_ = 0;
    alarmCued_ = titleCued_ = false;
    sfx_.clear();
    sfx_.push_back(kind == ComicKind::Act ? Sfx::Sting : Sfx::Whoosh);
}

int ComicPlayer::typedChars() const {
    double t = age_ - Timing::kTypeStart;
    if (t <= 0.0) return 0;
    int n = (int)(t * Timing::kCharsPerSec);
    int len = (int)full().size();
    return n > len ? len : n;
}

void ComicPlayer::advance() {
    if (!running_ || leaving_) return;
    if (typedChars() < (int)full().size() && age_ > fadeInLen()) { age_ = typingTime(); return; }       // the first press finishes the typing
    if (age_ < fadeInLen()) return;
    if (age_ < panelLength() - fadeOutLen()) age_ = panelLength() - fadeOutLen();                        // then the next panel (or the fade-out) starts
}

void ComicPlayer::skip() {
    if (!running_ || leaving_) return;
    leaving_ = true;
    leaveAge_ = 0.0;
    sfx_.push_back(Sfx::Click);
}

void ComicPlayer::next() {
    if (panel_ + 1 >= panelCount()) { leaving_ = true; leaveAge_ = 0.0; return; }
    ++panel_;
    age_ = 0.0;
    lastTyped_ = 0;
    alarmCued_ = titleCued_ = false;
    sfx_.push_back(Sfx::Whoosh);
}

bool ComicPlayer::update(double dt) {
    if (!running_) return false;
    total_ += dt;
    {   // the moving dot eases towards the current panel (even while leaving)
        float target = (float)(dotOffset_ + panel_);
        dotPos_ += (target - dotPos_) * (float)(dt * 5.0 > 1.0 ? 1.0 : dt * 5.0);
    }
    if (leaving_) {
        leaveAge_ += dt;
        if (leaveAge_ >= Timing::kLeave && !finishedReported_) { finishedReported_ = true; running_ = false; return true; }
        return false;
    }
    age_ += dt;
    int typed = typedChars();
    if (typed > lastTyped_) {                                  // a soft tick for every few letters
        if (typed / 3 != lastTyped_ / 3) sfx_.push_back(Sfx::Type);
        lastTyped_ = typed;
    }
    if (kind_ == ComicKind::Intro) {
        if (panel_ == panelCount() - 1 && !titleCued_ && age_ >= (double)titleStart()) { titleCued_ = true; sfx_.push_back(Sfx::Sting); }
    }
    if (kind_ == ComicKind::Finale && panel_ == panelCount() - 1 && !titleCued_ && age_ >= 0.4) { titleCued_ = true; sfx_.push_back(Sfx::Sting); }
    if (kind_ == ComicKind::Flashback) {
        if (panel_ == panelCount() - 1 && !alarmCued_ && age_ >= 0.5) { alarmCued_ = true; sfx_.push_back(Sfx::Beep); }
    }
    if (age_ >= panelLength()) next();
    return false;
}

int ComicPlayer::takeSfx() {
    if (sfx_.empty()) return -1;
    int s = sfx_[0];
    sfx_.erase(sfx_.begin());
    return s;
}

// ---- caption bar: chunky capitals on black, typed letter by letter ------------------------------------------------------------------------
void ComicPlayer::drawCaption(sf::RenderTarget& w, const Fonts& fonts) {
    const bool act = kind_ == ComicKind::Act;
    const float bar = act ? 150.f : kBar, top = act ? kH - 150.f - 6.f : 0.f;       // act cutscenes: the caption sits BELOW the picture
    sf::RectangleShape b(sf::Vector2f(kW, bar));
    b.setPosition(0.f, top);
    b.setFillColor(sf::Color(14, 10, 10));
    w.draw(b);
    const unsigned size = act ? 32 : 34;
    const sf::Font& f = fonts.victory();
    const sf::Color ink(240, 234, 244);
    List<std::string> lines = wrapText(f, full(), size, kW - 220.f);
    int shown = typedChars();
    int used = 0;
    float lineH = (float)size + 6.f;
    float y0 = top + (bar - lineH * (float)lines.size()) / 2.f - 2.f - (act ? 6.f : 0.f);
    for (size_t i = 0; i < lines.size(); ++i) {
        int len = (int)lines[i].size();
        int startIdx = used;
        int take = shown - used > len ? len : (shown - used > 0 ? shown - used : 0);
        used += len + 1;
        if (take <= 0) break;
        std::string part = lines[i].substr(0, (size_t)take);
        float tw = textWidth(f, lines[i], size);
        float x = kW / 2.f - tw / 2.f;
        drawText(w, f, part, x, y0 + (float)i * lineH, size, ink, false);
        bool typing = shown < (int)full().size();
        if (typing && shown >= startIdx && shown <= startIdx + len && ((int)(total_ * 2.5) % 2 == 0)) {                // the typing cursor (only while typing)
            float cw = textWidth(f, part, size);
            sf::RectangleShape cur(sf::Vector2f(4.f, (float)size));
            cur.setPosition(x + cw + 4.f, y0 + (float)i * lineH + 8.f);
            cur.setFillColor(ink);
            w.draw(cur);
        }
    }
}

// ---- the picture: grey art -> sepia shader -> ink hatching and dark corners -----------------------------------------------------------------
void ComicPlayer::drawPicture(sf::RenderTarget& w, const Fonts& fonts, double time) {
    sf::FloatRect r(0.f, kBar, kW, kH - kBar - kFoot);
    if (!shaderTried_) {
        shaderTried_ = true;
        shaderOk_ = sf::Shader::isAvailable() && sepia_.loadFromMemory(sepiaFragment(), sf::Shader::Fragment);
    }
    sf::Vector2u want((unsigned)r.width, (unsigned)r.height);
    if (rt_.getSize() != want && !rt_.create(want.x, want.y)) return;
    rt_.clear(sf::Color(232, 232, 232));
    rt_.setView(rt_.getDefaultView());
    if (kind_ == ComicKind::Intro) ComicArt::intro(panel_, rt_, sf::FloatRect(0.f, 0.f, r.width, r.height), (float)age_, time, tiles_, fonts, grade_ == IntroGrade::SpotColour || grade_ == IntroGrade::MidnightSpot);
    else if (kind_ == ComicKind::Finale) ComicArt::finale(panel_, rt_, sf::FloatRect(0.f, 0.f, r.width, r.height), (float)age_, time, tiles_, fonts, grade_ == IntroGrade::SpotColour || grade_ == IntroGrade::MidnightSpot);
    else if (kind_ == ComicKind::Flashback) ComicArt::flashback(panel_, rt_, sf::FloatRect(0.f, 0.f, r.width, r.height), (float)age_, time, tiles_, fonts, grade_ == IntroGrade::SpotColour || grade_ == IntroGrade::MidnightSpot);
    rt_.display();
    sf::Sprite sp(rt_.getTexture());
    sp.setPosition(r.left, r.top);
    if (shaderOk_) {
        sepia_.setUniform("texture", sf::Shader::CurrentTexture);
        sepia_.setUniform("glow", 0.f);
        sepia_.setUniform("size", sf::Vector2f(r.width, r.height));
        sepia_.setUniform("film", kind_ == ComicKind::Flashback ? 1.f : 0.f);
        sepia_.setUniform("tm", (float)total_);
        const bool past = kind_ == ComicKind::Flashback;
        sepia_.setUniform("rewind", past && panel_ == 0 ? (float)(age_ < 0.8 ? 0.8 - age_ : 0.0) / 0.8f : 0.f);
        int g = grade_ == IntroGrade::Split ? (past ? IntroGrade::Sepia : IntroGrade::Midnight) : grade_;            // the "split" grade is sepia for the past, blue for now
        const bool spotGrade = grade_ == IntroGrade::SpotColour || grade_ == IntroGrade::MidnightSpot;
        sf::Glsl::Vec3 dk, md, lt;
        switch (g) {
            case IntroGrade::Sepia: dk = sf::Glsl::Vec3(0.12f, 0.09f, 0.06f); md = sf::Glsl::Vec3(0.52f, 0.43f, 0.30f); lt = sf::Glsl::Vec3(0.93f, 0.89f, 0.72f); break;
            case IntroGrade::NoirGreen: dk = sf::Glsl::Vec3(0.02f, 0.05f, 0.04f); md = sf::Glsl::Vec3(0.10f, 0.42f, 0.32f); lt = sf::Glsl::Vec3(0.90f, 0.99f, 0.90f); break;
            case IntroGrade::SirenRed: dk = sf::Glsl::Vec3(0.05f, 0.02f, 0.03f); md = sf::Glsl::Vec3(0.62f, 0.10f, 0.14f); lt = sf::Glsl::Vec3(1.00f, 0.93f, 0.86f); break;
            case IntroGrade::SpotColour: dk = sf::Glsl::Vec3(0.04f, 0.05f, 0.13f); md = sf::Glsl::Vec3(0.40f, 0.42f, 0.60f); lt = sf::Glsl::Vec3(0.96f, 0.95f, 0.98f); break;      // slate-violet ink; people keep their colours
            default: dk = sf::Glsl::Vec3(0.04f, 0.06f, 0.15f); md = sf::Glsl::Vec3(0.30f, 0.34f, 0.62f); lt = sf::Glsl::Vec3(0.88f, 0.92f, 1.00f); break;   // midnight
        }
        float film = kind_ == ComicKind::Flashback ? 1.f : 0.f;
        sepia_.setUniform("film", film);
        sepia_.setUniform("inkDark", dk);
        sepia_.setUniform("inkMid", md);
        sepia_.setUniform("inkLight", lt);
        sepia_.setUniform("spot", spotGrade ? 1.f : 0.f);
        w.draw(sp, &sepia_);
    } else {
        sp.setColor(sf::Color(236, 214, 160));
        w.draw(sp);
    }
}

// ---- an act cutscene: the scene in a white frame, spotlight vignette, caption below (see the reference comics) -----------------------------------
void ComicPlayer::drawActScene(sf::RenderTarget& w, const Fonts& fonts, sf::Vector2f, double time) {
    const sf::FloatRect pic(60.f, 30.f, 1160.f, 560.f);
    if (!shaderTried_) {
        shaderTried_ = true;
        shaderOk_ = sf::Shader::isAvailable() && sepia_.loadFromMemory(sepiaFragment(), sf::Shader::Fragment);
    }
    if (!vigOk_ && sf::Shader::isAvailable()) vigOk_ = vignette_.loadFromMemory(vignetteFragment(), sf::Shader::Fragment);
    sf::Vector2u want((unsigned)pic.width, (unsigned)pic.height);
    if (rt_.getSize() != want && !rt_.create(want.x, want.y)) return;
    rt_.clear(sf::Color(10, 10, 14));
    rt_.setView(rt_.getDefaultView());
    ComicArt::act(act_, rt_, sf::FloatRect(0.f, 0.f, pic.width, pic.height), (float)total_, time, tiles_, fonts);
    rt_.display();
    sf::Sprite sp(rt_.getTexture());
    sp.setPosition(pic.left, pic.top);
    if (vigOk_) {
        vignette_.setUniform("texture", sf::Shader::CurrentTexture);
        vignette_.setUniform("size", sf::Vector2f(pic.width, pic.height));
        w.draw(sp, &vignette_);
    } else w.draw(sp);
    sf::RectangleShape frame(sf::Vector2f(pic.width, pic.height));              // the white frame
    frame.setPosition(pic.left, pic.top);
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineThickness(6.f);
    frame.setOutlineColor(sf::Color(246, 244, 238));
    w.draw(frame);
}

// the title slams in on the last panel of the intro
void ComicPlayer::drawTitleCard(sf::RenderTarget& w, const Fonts& fonts, LogoArt& logo, double time) {
    float k = clamp01(((float)age_ - titleStart()) / 0.45f);
    if (k <= 0.f) return;
    sf::RectangleShape dim(sf::Vector2f(kW, kH - kBar - kFoot));
    dim.setPosition(0.f, kBar);
    dim.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(150.f * k)));
    w.draw(dim);
    float s = 0.54f * easeOutBack(k);
    logo.draw(w, fonts, sf::Vector2f(kW / 2.f, kBar + 250.f), s, time);
    if (k >= 1.f) {
        drawRoundRect(w, sf::FloatRect(kW / 2.f - 290.f, kBar + 462.f, 580.f, 64.f), 14.f, sf::Color(14, 12, 24, 190), sf::Color::Transparent, 0.f);
        drawRole(w, fonts, TypeRole::Heading, "THE ESCAPE NETWORK", kW / 2.f, kBar + 468.f, 38);
    }
}

void ComicPlayer::draw(sf::RenderTarget& w, const Fonts& fonts, LogoArt& logo, sf::Vector2f mouse, double time) {
    if (!running_ && !leaving_) return;
    w.clear(sf::Color(8, 6, 6));
    if (kind_ == ComicKind::Act) drawActScene(w, fonts, mouse, time);
    else {
        drawPicture(w, fonts, time);
        if (kind_ == ComicKind::Intro && panel_ == panelCount() - 1) drawTitleCard(w, fonts, logo, time);
    }
    drawCaption(w, fonts);
    // footer: SKIP and the progress dots
    sf::FloatRect sk = skipRect();
    bool hot = sk.contains(mouse);
    sf::RectangleShape foot(sf::Vector2f(kW, kFoot));
    foot.setPosition(0.f, kH - kFoot);
    foot.setFillColor(sf::Color(14, 10, 10));
    if (kind_ != ComicKind::Act) w.draw(foot);
    drawRole(w, fonts, TypeRole::Victory, "SKIP", sk.left + sk.width / 2.f, sk.top + 4.f, 44, true, hot ? sf::Color(255, 244, 200) : sf::Color(228, 216, 176));
    {   // the progress dots: one row for the whole story; a gold dot glides from panel to panel
        const int total = dotTotal_ > 0 ? dotTotal_ : panelCount();
        for (int i = 0; i < total; ++i) {
            sf::CircleShape d(4.f);
            d.setOrigin(4.f, 4.f);
            d.setPosition(40.f + (float)i * 22.f, kH - kFoot / 2.f);
            d.setFillColor((float)i < dotPos_ - 0.3f ? sf::Color(190, 176, 140) : sf::Color(96, 88, 72));
            w.draw(d);
        }
        sf::CircleShape cur(7.f, 20);
        cur.setOrigin(7.f, 7.f);
        cur.setPosition(40.f + dotPos_ * 22.f, kH - kFoot / 2.f);
        cur.setFillColor(sf::Color(244, 224, 150));
        cur.setOutlineThickness(2.f);
        cur.setOutlineColor(sf::Color(14, 10, 10));
        w.draw(cur);
    }
    // fade to / from black between panels, and when leaving
    float a = 0.f;
    if (fadeInLen() > 0.0 && age_ < fadeInLen()) a = 1.f - (float)(age_ / fadeInLen());
    else if (fadeOutLen() > 0.0 && age_ > panelLength() - fadeOutLen()) a = (float)((age_ - (panelLength() - fadeOutLen())) / fadeOutLen());
    if (leaving_) a = (float)clamp01((float)(leaveAge_ / Timing::kLeave));
    if (a > 0.f) {
        sf::RectangleShape black(sf::Vector2f(kW, kH));
        black.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(255.f * clamp01(a))));
        w.draw(black);
    }
}
