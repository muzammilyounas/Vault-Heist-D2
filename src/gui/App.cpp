#include "App.h"
#include <cmath>
#include <iostream>
#include "CityScene.h"
#include "Characters.h"
#include "GraphRenderer.h"
#include "Theme.h"
#include "UiKit.h"


App::App() : save_("savegame.txt") {
    win_.create(sf::VideoMode(kW, kH), "Vault Heist: The Escape Network", sf::Style::Titlebar | sf::Style::Close);
    win_.setFramerateLimit(60);
    if (!fonts_.load("assets")) { error_ = "Could not load the fonts from the assets folder (run the game from the project folder)."; return; }
    std::string err;
    if (!levels_.loadFolder("levels", err)) { error_ = "Could not load the levels: " + err; return; }
    save_.load();
    sound_.start("assets");
    ok_ = true;
}

// ---------------------------------------------------------------------------------------------------------------------------
// flow
// ---------------------------------------------------------------------------------------------------------------------------
void App::go(int screen) {
    screen_ = screen;
    screenAge_ = 0.0;
    running_ = false;
    sound_.play(Sfx::Whoosh);
}

bool App::unlocked(const std::string& id) const {
    int i = levels_.indexOf(id);
    if (i <= 0) return i == 0;
    return save_.stars(levels_.campaign()[i - 1].id) >= 1;
}

void App::startLevel(const std::string& id) {
    Box<Level> l = levels_.create(id);
    if (!l) return;
    level_ = mv(l);
    levelId_ = id;
    running_ = false;
    runTimer_ = 0.0;
    endTimer_ = -1.0;
    seenMistakes_ = 0;
    seenActions_ = 0;
    go(Scr::Play);
    sound_.play(Sfx::Sting);
}

void App::finishLevel() {
    if (!level_) return;
    if (level_->status == LevelStatus::Won) {
        save_.record(levelId_, level_->stars());
        save_.save();
    }
    go(Scr::Result);
    sound_.play(level_->status == LevelStatus::Won ? Sfx::Win : Sfx::Lose);
}

void App::back() {
    if (screen_ == Scr::Menu) win_.close();
    else if (screen_ == Scr::Play || screen_ == Scr::Result) go(Scr::Map);
    else go(Scr::Menu);
}

// ---------------------------------------------------------------------------------------------------------------------------
// buttons
// ---------------------------------------------------------------------------------------------------------------------------
List<Button> App::buttons() const {
    List<Button> out;
    auto add = [&](float x, float y, float w, float h, const std::string& label, const std::string& id, bool enabled = true, bool hot = false) {
        Button b;
        b.rect = sf::FloatRect(x, y, w, h);
        b.label = label;
        b.id = id;
        b.enabled = enabled;
        b.highlight = hot;
        out.push_back(b);
    };
    if (screen_ == Scr::Menu) {
        add(490.f, 478.f, 300.f, 52.f, "Start Campaign", "#start", true, true);
        add(490.f, 542.f, 300.f, 52.f, "Instructions", "#help");
        add(490.f, 606.f, 300.f, 52.f, "Exit", "#exit");
    } else if (screen_ == Scr::Instructions) {
        add(40.f, 706.f, 180.f, 48.f, "Back", "#back");
    } else if (screen_ == Scr::Map) {
        add(40.f, 706.f, 180.f, 48.f, "Main menu", "#back");
        for (int a = 1; a <= 5; ++a) {
            List<const LevelDef*> ls = levels_.levelsOfAct(a);
            for (int k = 0; k < (int)ls.size(); ++k)
                add(360.f + k * 330.f, 108.f + (a - 1) * 116.f, 310.f, 100.f, ls[k]->id, ls[k]->id, unlocked(ls[k]->id));
        }
    } else if (screen_ == Scr::Play && level_) {
        List<std::string> lb = level_->buttons();
        float x = 20.f;
        for (int i = 0; i < (int)lb.size(); ++i) {
            float w = textWidth(fonts_.ui(), lb[i], 18) + 36.f;
            if (w < 90.f) w = 90.f;
            add(x, 676.f, w, 40.f, lb[i], lb[i], level_->status == LevelStatus::Playing, true);
            x += w + 10.f;
        }
        bool playing = level_->status == LevelStatus::Playing;
        add(20.f, 726.f, 150.f, 40.f, running_ ? "Pause" : "Run", "#run", playing);
        add(180.f, 726.f, 150.f, 40.f, "Step", "#step", playing);
        add(340.f, 726.f, 150.f, 40.f, "Restart", "#restart");
        add(1100.f, 726.f, 160.f, 40.f, "Campaign map", "#map");
    } else if (screen_ == Scr::Result && level_) {
        const LevelDef* nx = levels_.next(levelId_);
        bool won = level_->status == LevelStatus::Won;
        add(250.f, 706.f, 240.f, 52.f, "Next mission", "#next", won && nx != nullptr, won);
        add(520.f, 706.f, 240.f, 52.f, "Retry", "#retry", true, !won);
        add(790.f, 706.f, 240.f, 52.f, "Campaign map", "#map");
    }
    return out;
}

void App::drawButtons(sf::Vector2f mouse) {
    List<Button> bs = buttons();
    if (screen_ == Scr::Map) {
        // level cards are drawn by drawMap; only the back button here
        for (int i = 0; i < (int)bs.size(); ++i) if (bs[i].id == "#back") bs[i].draw(win_, fonts_, mouse);
        return;
    }
    for (int i = 0; i < (int)bs.size(); ++i) bs[i].draw(win_, fonts_, mouse);
}

// ---------------------------------------------------------------------------------------------------------------------------
// input
// ---------------------------------------------------------------------------------------------------------------------------
void App::handle(const sf::Event& e) {
    if (e.type == sf::Event::Closed) { win_.close(); return; }
    if (e.type == sf::Event::KeyPressed) {
        if (e.key.code == sf::Keyboard::Escape) back();
        else if (e.key.code == sf::Keyboard::F2) sound_.toggleMute();
        else if (screen_ == Scr::Play && e.key.code == sf::Keyboard::Space) press("#step");
        else if (screen_ == Scr::Play && e.key.code == sf::Keyboard::R) press("#restart");
        return;
    }
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
        click(sf::Vector2f((float)e.mouseButton.x, (float)e.mouseButton.y));
}

void App::click(sf::Vector2f p) {
    List<Button> bs = buttons();
    for (int i = 0; i < (int)bs.size(); ++i) {
        if (!bs[i].contains(p)) continue;
        if (!bs[i].enabled) { sound_.play(Sfx::Locked); return; }
        sound_.play(Sfx::Click);
        press(bs[i].id);
        return;
    }
    if (screen_ == Scr::Play && level_ && canvasRect().contains(p) && level_->status == LevelStatus::Playing) {
        int v = GraphRenderer::hitVertex(level_->graph(), graphRect(), p);
        if (v >= 0) { level_->clickVertex(v); afterAction(); return; }
        int e = GraphRenderer::hitEdge(level_->graph(), graphRect(), p);
        if (e >= 0) { level_->clickEdge(e); afterAction(); }
    }
}

void App::press(const std::string& id) {
    if (id == "#start") go(Scr::Map);
    else if (id == "#help") go(Scr::Instructions);
    else if (id == "#exit") win_.close();
    else if (id == "#back" || id == "#map") { if (id == "#back") back(); else go(Scr::Map); }
    else if (id == "#retry" || id == "#restart") startLevel(levelId_);
    else if (id == "#next") { const LevelDef* nx = levels_.next(levelId_); if (nx && unlocked(nx->id)) startLevel(nx->id); }
    else if (id == "#run") { if (level_ && level_->status == LevelStatus::Playing) { running_ = !running_; runTimer_ = 0.0; } }
    else if (id == "#step") { if (level_ && level_->status == LevelStatus::Playing) { running_ = false; level_->step(); afterAction(); } }
    else if (screen_ == Scr::Map && levels_.find(id)) { if (unlocked(id)) startLevel(id); }
    else if (screen_ == Scr::Play && level_) { level_->pressButton(id); afterAction(); }
}

// sound cues and end-of-level detection after anything that changed the level
void App::afterAction() {
    if (!level_) return;
    if (level_->score.mistakes > seenMistakes_) sound_.play(Sfx::Bad);
    else if (level_->actions > seenActions_) sound_.play(Sfx::Good);
    seenMistakes_ = level_->score.mistakes;
    seenActions_ = level_->actions;
    if (level_->status != LevelStatus::Playing && endTimer_ < 0.0) { endTimer_ = 0.0; running_ = false; }
}

void App::update(double dt) {
    time_ += dt;
    screenAge_ += dt;
    if (screen_ != Scr::Play || !level_) return;
    if (running_ && level_->status == LevelStatus::Playing) {
        runTimer_ += dt;
        if (runTimer_ >= 0.7) {
            runTimer_ = 0.0;
            if (!level_->step()) running_ = false;
            afterAction();
        }
    }
    if (endTimer_ >= 0.0) {
        endTimer_ += dt;
        if (endTimer_ > 1.5) { endTimer_ = -1.0; finishLevel(); }
    }
}

int App::run() {
    while (win_.isOpen()) {
        sf::Event e;
        while (win_.pollEvent(e)) {
#ifdef VH_DEV
            if (dev_.active()) { if (e.type == sf::Event::Closed) win_.close(); continue; }      // a script is playing: the real mouse and keyboard are ignored
#endif
            if (ok_) handle(e); else if (e.type == sf::Event::Closed) win_.close();
        }
#ifdef VH_DEV
        if (dev_.active()) { dev_.tick(*this); update(1.0 / 60.0); clock_.restart(); }       // fixed time step: every run looks the same
        else
#endif
        update(clock_.restart().asSeconds());
        win_.clear(sf::Color(20, 14, 30));
        if (!ok_) {
            std::cerr << error_ << "\n";
            return 1;
        }
        sound_.beginFrame();
        draw();
#ifdef VH_DEV
        dev_.afterDraw(win_);
#endif
        sound_.endFrame();
        win_.display();
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------------------------------------
// drawing
// ---------------------------------------------------------------------------------------------------------------------------
void App::draw() {
    sf::Vector2f mouse = win_.mapPixelToCoords(sf::Mouse::getPosition(win_));
#ifdef VH_DEV
    if (dev_.active()) mouse = dev_.mouse();
#endif
    if (screen_ == Scr::Menu) drawMenu(mouse);
    else if (screen_ == Scr::Instructions) drawInstructions(mouse);
    else if (screen_ == Scr::Map) drawMap(mouse);
    else if (screen_ == Scr::Play) drawPlay(mouse);
    else drawResult(mouse);
    // quick fade-in after every screen change
    if (screenAge_ < 0.35) {
        sf::RectangleShape veil(sf::Vector2f((float)kW, (float)kH));
        veil.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(255.0 * (1.0 - screenAge_ / 0.35))));
        win_.draw(veil);
    }
}

void App::drawMenu(sf::Vector2f mouse) {
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), 0, time_, RobberPose::Walk, 0.14f);
    logo_.draw(win_, fonts_, sf::Vector2f(640.f, 220.f), 0.5f, time_);
    drawRoundRect(win_, sf::FloatRect(380.f, 396.f, 520.f, 64.f), 14.f, sf::Color(14, 12, 24, 190), sf::Color::Transparent, 0.f);
    drawRole(win_, fonts_, TypeRole::Heading, "THE ESCAPE NETWORK", 640.f, 402.f, 38);
    drawButtons(mouse);
    drawRoundRect(win_, sf::FloatRect(240.f, 728.f, 800.f, 38.f), 10.f, sf::Color(14, 12, 24, 225), Theme::Ink(), 2.f);
    drawText(win_, fonts_.regular, CityScene::storyLine(0), 640.f, 737.f, 16, Theme::Text(), true);
}

void App::drawInstructions(sf::Vector2f mouse) {
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), 0, time_, RobberPose::Idle, 0.9f, false);
    drawPanel(win_, sf::FloatRect(40.f, 30.f, 1200.f, 660.f), Theme::PanelDeep(), Theme::Gold());
    drawRole(win_, fonts_, TypeRole::Heading, "HOW TO PLAY", 640.f, 40.f, 36);
    float y = 100.f;
    const char* lines[] = {
        "Bob has the loot. Cross the city of districts (vertices) and streets (edges) to the airfield, and learn ten graph algorithms on the way.",
        "Click a district or a street to make your move. Run lets the game play the next correct moves by itself, Step does one move, Restart starts the mission again.",
        "Run and Step are an assist: a mission finished with help earns at most 1 star.",
        "Colours: grey = unused, gold = current, blue = frontier, teal = visited, green + check mark = accepted, red + cross (dashed line) = rejected. Every state also has a symbol, so colour is never the only clue.",
        "Heat: the alarm meter fills with every mistake (and, on route missions, with the travel cost of your route). When it is full the mission is lost. Route missions have capacity = ceil(1.5 x optimal cost) + 2.",
        "Stars: 3 = optimal and no mistakes, 2 = within 1.25x of the optimal cost with at most one mistake (route missions) or exactly one mistake, 1 = completed before the heat ran out, 0 = failed (restart is always allowed).",
        "Missions unlock one after another: finish the previous mission with at least one star.",
        "Keys: Space = Step, R = Restart, Esc = back, F2 = mute.",
    };
    for (int i = 0; i < 8; ++i) y = drawWrapped(win_, fonts_.regular, lines[i], 70.f, y, 18, Theme::Text(), 1140.f, 5.f) + 14.f;
    drawButtons(mouse);
}

void App::drawStars(sf::Vector2f c, int stars, float size) {
    for (int i = 0; i < 3; ++i) {
        sf::Color fill = i < stars ? Theme::Gold() : sf::Color(70, 66, 80);
        drawStar(win_, sf::Vector2f(c.x + (i - 1) * size * 2.1f, c.y), size, fill, 0.f, Theme::Ink(), 2.f);
    }
}

void App::drawMap(sf::Vector2f mouse) {
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), 3, time_, RobberPose::Walk, 0.93f);
    sf::RectangleShape dim(sf::Vector2f((float)kW, (float)kH));
    dim.setFillColor(sf::Color(0, 0, 0, 110));
    win_.draw(dim);
    drawRole(win_, fonts_, TypeRole::Heading, "CAMPAIGN MAP", 640.f, 14.f, 38);
    drawText(win_, fonts_.symbols, "Stars: " + std::to_string(save_.totalStars()) + " / 30", 40.f, 30.f, 20, Theme::Gold());
    for (int a = 1; a <= 5; ++a) {
        float y = 108.f + (a - 1) * 116.f;
        drawPanel(win_, sf::FloatRect(30.f, y, 316.f, 100.f), Theme::PanelDeep(), Theme::PanelEdge());
        drawText(win_, fonts_.ui(), "ACT " + std::to_string(a), 44.f, y + 6.f, 22, Theme::Gold());
        drawWrapped(win_, fonts_.regular, levels_.actTitle(a), 44.f, y + 38.f, 16, Theme::Text(), 290.f, 3.f);
    }
    List<Button> bs = buttons();
    for (int i = 0; i < (int)bs.size(); ++i) {
        if (bs[i].id == "#back") continue;
        const LevelDef* d = levels_.find(bs[i].id);
        if (!d) continue;
        sf::FloatRect r = bs[i].rect;
        int stars = save_.stars(d->id);
        bool locked = !bs[i].enabled;
        bool hover = !locked && r.contains(mouse);
        sf::Color fill = locked ? sf::Color(70, 68, 78, 235) : (stars > 0 ? sf::Color(58, 96, 70, 240) : Theme::Panel());
        drawPanel(win_, r, fill, hover ? Theme::Gold() : Theme::PanelEdge());
        drawText(win_, fonts_.ui(), d->id + "  " + ellipsize(fonts_.ui(), d->title, 22, r.width - 80.f), r.left + 14.f, r.top + 8.f, 22, locked ? Theme::Dim() : Theme::Text());
        List<std::string> cl = wrapText(fonts_.regular, d->concept_, 13, r.width - 28.f);
        for (int k = 0; k < (int)cl.size() && k < 2; ++k) {
            std::string line = cl[k];
            if (k == 1 && (int)cl.size() > 2) line = ellipsize(fonts_.regular, line + " ...", 13, r.width - 28.f);
            drawText(win_, fonts_.regular, line, r.left + 14.f, r.top + 38.f + k * 17.f, 13, Theme::Dim());
        }
        std::string status = locked ? "LOCKED" : (stars > 0 ? "CLEARED" : "NOT CLEARED");
        drawText(win_, fonts_.symbols, status, r.left + 14.f, r.top + 76.f, 14, locked ? Theme::Dim() : (stars > 0 ? Theme::Ok() : Theme::Gold()));
        if (locked) Ui::padlock(win_, sf::Vector2f(r.left + r.width - 30.f, r.top + 76.f), 0.45f, 0.f, true);
        else drawStars(sf::Vector2f(r.left + r.width - 62.f, r.top + 82.f), stars, 11.f);
    }
    drawButtons(mouse);
}

void App::drawHeat(float x, float y, float w) {
    const ScoreState& s = level_->score;
    float frac = s.capacity > 0 ? (float)s.heat / (float)s.capacity : 1.f;
    if (frac > 1.f) frac = 1.f;
    drawText(win_, fonts_.hud(), "HEAT", x, y - 2.f, 22, Theme::Gold());
    float bx = x + 66.f;
    drawRoundRect(win_, sf::FloatRect(bx, y, w, kHeatBarHeight), 8.f, sf::Color(30, 22, 26), Theme::Ink(), 2.f);
    sf::Color fill = frac < 0.5f ? Theme::Ok() : (frac < 0.8f ? Theme::Warning() : Theme::Violation());
    if (frac > 0.f) drawRoundRect(win_, sf::FloatRect(bx + 2.f, y + 2.f, (w - 4.f) * frac, kHeatBarHeight - 4.f), 6.f, fill, sf::Color::Transparent, 0.f);
    drawText(win_, fonts_.hud(), std::to_string(s.heat) + " / " + std::to_string(s.capacity), bx + w / 2.f, y - 1.f, 20, Theme::Text(), true);
}

void App::drawPlay(sf::Vector2f mouse) {
    if (!level_) return;
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), level_->def.act, time_, RobberPose::Idle, 0.5f, false);
    sf::RectangleShape dim(sf::Vector2f((float)kW, (float)kH));
    dim.setFillColor(sf::Color(0, 0, 0, 120));
    win_.draw(dim);

    // top bar
    drawPanel(win_, sf::FloatRect(20.f, 10.f, 1240.f, 54.f), Theme::PanelDeep(), Theme::PanelEdge());
    drawText(win_, fonts_.ui(), level_->def.id + "  " + level_->def.title, 34.f, 18.f, 26, Theme::Text());
    drawHeat(520.f, 26.f, 200.f);
    const ScoreState& sc = level_->score;
    std::string info = "Mistakes: " + std::to_string(sc.mistakes);
    if (sc.routeLevel) info += "   Route cost: " + std::to_string(sc.routeCost) + " (best " + std::to_string(sc.optimal) + ")";
    drawText(win_, fonts_.symbols, info, 850.f, 14.f, 14, Theme::Dim());
    if (sc.assisted) drawText(win_, fonts_.symbols, "Assisted: max 1 star", 850.f, 36.f, 14, Theme::Warning());
    else if (level_->roundNumber() > 0) drawText(win_, fonts_.symbols, "Round " + std::to_string(level_->roundNumber()), 850.f, 36.f, 14, Theme::Gold());
    if (level_->roundNumber() > 0 && sc.assisted) drawText(win_, fonts_.symbols, "Round " + std::to_string(level_->roundNumber()), 1100.f, 36.f, 14, Theme::Gold());

    // graph canvas
    drawPanel(win_, canvasRect(), sf::Color(24, 22, 34, 225), Theme::PanelEdge());
    GraphRenderer::draw(win_, fonts_, *level_, graphRect(), mouse, time_);
    GraphRenderer::drawLegend(win_, fonts_, 34.f, 548.f);

    // state panel
    sf::FloatRect pr(880.f, 74.f, 380.f, 500.f);
    drawPanel(win_, pr, sf::Color(24, 22, 34, 235), Theme::PanelEdge());
    drawText(win_, fonts_.ui(), "STATE", pr.left + 14.f, pr.top + 8.f, 22, Theme::Gold());
    float y = pr.top + 42.f;
    std::string ph = level_->phaseTitle();
    if (!ph.empty()) y = drawWrapped(win_, fonts_.symbols, ph, pr.left + 14.f, y, 16, Theme::Text(), pr.width - 28.f, 3.f) + 6.f;
    List<std::string> lines = level_->panel();
    for (int i = 0; i < (int)lines.size(); ++i) {
        if (y > pr.top + pr.height - 24.f) { drawText(win_, fonts_.regular, "...", pr.left + 14.f, y, 15, Theme::Dim()); break; }
        if (lines[i].empty()) { y += 6.f; continue; }
        y = drawWrapped(win_, fonts_.regular, lines[i], pr.left + 14.f, y, 14, Theme::Text(), pr.width - 28.f, 1.f) + 1.f;
    }

    // mission text and feedback
    drawPanel(win_, sf::FloatRect(20.f, 584.f, 1240.f, 84.f), Theme::PanelDeep(), Theme::PanelEdge());
    float ty = drawWrapped(win_, fonts_.regular, level_->objective(), 34.f, 590.f, 16, Theme::Text(), 1210.f, 3.f);
    if (!level_->message.empty())
        drawWrapped(win_, fonts_.symbols, level_->message, 34.f, ty + 4.f, 15, level_->messageIsError ? Theme::Error() : Theme::Ok(), 1210.f, 3.f);
    if (endTimer_ >= 0.0) {
        bool won = level_->status == LevelStatus::Won;
        drawRole(win_, fonts_, TypeRole::Victory, won ? "MISSION CLEARED" : "ALARM! BUSTED", 440.f, 250.f, 60, true, won ? Theme::Gold() : Theme::Red());
    }
    drawButtons(mouse);
}

void App::drawResult(sf::Vector2f mouse) {
    if (!level_) return;
    bool won = level_->status == LevelStatus::Won;
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), level_->def.act, time_, won ? RobberPose::Cheer : RobberPose::Busted, 0.1f);
    sf::RectangleShape dim(sf::Vector2f((float)kW, (float)kH));
    dim.setFillColor(sf::Color(0, 0, 0, 90));
    win_.draw(dim);
    drawRole(win_, fonts_, TypeRole::Victory, won ? "MISSION CLEARED" : "BUSTED", 700.f, 14.f, 52, true, won ? Theme::Gold() : Theme::Red());
    drawText(win_, fonts_.ui(), level_->def.id + "  " + level_->def.title, 700.f, 76.f, 26, Theme::Text(), true);
    drawStars(sf::Vector2f(700.f, 138.f), level_->stars(), 22.f);
    drawText(win_, fonts_.symbols, won ? "Result: success" : "Result: failure - the heat meter filled up or the answer was invalid", 700.f, 170.f, 16, won ? Theme::Ok() : Theme::Error(), true);

    sf::FloatRect pr(250.f, 204.f, 780.f, 490.f);
    drawPanel(win_, pr, Theme::PanelDeep(), Theme::Gold());
    float y = pr.top + 12.f;
    const ScoreState& s = level_->score;
    std::string stats = "Heat " + std::to_string(s.heat) + "/" + std::to_string(s.capacity) + "   Mistakes " + std::to_string(s.mistakes) + "   Actions " + std::to_string(level_->actions);
    if (s.routeLevel) stats += "   Route cost " + std::to_string(s.routeCost) + " (optimal " + std::to_string(s.optimal) + ")";
    if (s.assisted) stats += "   Assisted: max 1 star";
    y = drawWrapped(win_, fonts_.symbols, stats, pr.left + 16.f, y, 15, Theme::Dim(), pr.width - 32.f, 3.f) + 12.f;
    drawText(win_, fonts_.ui(), "REFERENCE ANSWER", pr.left + 16.f, y, 20, Theme::Gold());
    y = drawWrapped(win_, fonts_.regular, level_->reference, pr.left + 16.f, y + 30.f, 16, Theme::Text(), pr.width - 32.f, 4.f) + 14.f;
    drawText(win_, fonts_.ui(), "WHY IT WORKS", pr.left + 16.f, y, 20, Theme::Gold());
    std::string why = won ? level_->winText : (level_->message.empty() ? level_->def.concept_ : level_->message);
    if (why.empty()) why = level_->def.concept_;
    drawWrapped(win_, fonts_.regular, why, pr.left + 16.f, y + 30.f, 16, Theme::Text(), pr.width - 32.f, 4.f);
    drawButtons(mouse);
}
