#include "App.h"
#include "PlayScene.h"
#include "Cartoon.h"
#include <cstdlib>
#include <cmath>
#include <iostream>
#include "CityScene.h"
#include "Characters.h"
#include "GraphRenderer.h"
#include "Theme.h"
#include "UiKit.h"


App::App() : save_("savegame.txt") {
    createWindow(false);
    if (!fonts_.load("assets")) { error_ = "Could not load the fonts from the assets folder (run the game from the project folder)."; return; }
    std::string err;
    if (!levels_.loadFolder("levels", err)) { error_ = "Could not load the levels: " + err; return; }
    save_.load();
    comic_.load("assets");
    std::string storyErr;
    if (!story_.loadFile("levels/story.json", storyErr)) std::cerr << "Story not loaded (the game still works without it): " << storyErr << "\n";
    else {
        std::string problem = story_.check(levels_);
        if (!problem.empty()) std::cerr << "Story warning: " << problem << "\n";
    }
    sound_.start("assets");
    ok_ = true;
}

// ---------------------------------------------------------------------------------------------------------------------------
// flow
// ---------------------------------------------------------------------------------------------------------------------------
void App::go(int screen) {
    lockedId_.clear();
    hintOpen_ = false;
    newPageOpen_ = false;
    screen_ = screen;
    screenAge_ = 0.0;
    running_ = false;
    sound_.play(Sfx::Whoosh);
}

bool App::unlocked(const std::string& id) const {
    int i = levels_.indexOf(id);
    if (i <= 0) return i == 0;
    if (cheatOpenAll_ || save_.owns(ShopItem::CityPass)) return i >= 0;     // OPENALL cheat, or the City Pass bought in the shop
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
    const bool firstClear = level_->status == LevelStatus::Won && save_.stars(levelId_) == 0;
    if (level_->status == LevelStatus::Won) {
        save_.record(levelId_, level_->stars());
        save_.save();
    }
    go(Scr::Result);
    newPageOpen_ = firstClear && story_.loaded() && story_.mission(levelId_) != nullptr;          // a new page of Bob's notebook
    sound_.play(level_->status == LevelStatus::Won ? Sfx::Win : Sfx::Lose);
}

// The game is drawn in a fixed 1280 x 780 space.  The window may be any size: the view keeps the aspect ratio (black bars at the sides or
// at the top and bottom), so clicks and drawing stay correct in a resized window and in full screen.
void App::createWindow(bool fullscreen) {
    fullscreen_ = fullscreen;
    // "Full screen" is a borderless window the size of the desktop.  (SFML's own sf::Style::Fullscreen crashes on current Macs: its list of
    // fullscreen modes comes back empty.)  The normal window is resizable, so the green button of macOS also works.
    if (fullscreen) {
        win_.create(sf::VideoMode::getDesktopMode(), "Vault Heist: The Escape Network", sf::Style::None);
        win_.setPosition(sf::Vector2i(0, 0));
    } else {
        win_.create(sf::VideoMode(kW, kH), "Vault Heist: The Escape Network", sf::Style::Default);       // Default = title bar + resize + close
    }
    win_.setFramerateLimit(60);
    applyView();
}

void App::applyView() {
    sf::Vector2u s = win_.getSize();
    if (s.x == 0 || s.y == 0) return;
    float windowAspect = (float)s.x / (float)s.y, gameAspect = (float)kW / (float)kH;
    sf::FloatRect vp(0.f, 0.f, 1.f, 1.f);
    if (windowAspect > gameAspect) { vp.width = gameAspect / windowAspect; vp.left = (1.f - vp.width) / 2.f; }
    else { vp.height = windowAspect / gameAspect; vp.top = (1.f - vp.height) / 2.f; }
    sf::View v(sf::FloatRect(0.f, 0.f, (float)kW, (float)kH));
    v.setViewport(vp);
    win_.setView(v);
}

void App::toggleFullscreen() {
    createWindow(!fullscreen_);
}

void App::startComic(int kind) {
    if (!story_.loaded()) { chainIntro_ = false; go(previewMode_ ? Scr::Preview : Scr::Map); return; }
    screen_ = Scr::Comic;
    screenAge_ = 0.0;
    running_ = false;
    comic_.setGrade(introGrade_);
    comic_.start(kind, kind == ComicKind::Flashback ? story_.flashback() : kind == ComicKind::Finale ? story_.finale() : story_.intro());
}

void App::startStory() {
    previewMode_ = false;
    chainIntro_ = true;
    startComic(ComicKind::Flashback);
    comic_.setDots(0, 8, 0.f);                                    // 3 flashback dots + 5 intro dots in one row
}

// function keys / preview list: 1 flashback, 2 intro, 3..7 the cutscenes of acts 1..5 (each returns to the preview list afterwards)
void App::previewScene(int key) {
    if (!story_.loaded()) return;
    previewMode_ = true;
    chainIntro_ = false;
    if (key == 1) startComic(ComicKind::Flashback);
    else if (key == 2) startComic(ComicKind::Intro);
    else if (key >= 3 && key <= 7) startActScene(key - 2, "");
    else if (key == 8) startFinale();
    else if (key == 9) startCredits();
}

void App::startActScene(int act, const std::string& thenLevel) {
    const ActStory* a = story_.loaded() ? story_.act(act) : nullptr;
    if (!a || a->cutscene.size() == 0) { if (thenLevel.empty()) go(Scr::Map); else startLevel(thenLevel); return; }
    afterComicLevel_ = thenLevel;
    screen_ = Scr::Comic;
    screenAge_ = 0.0;
    running_ = false;
    comic_.start(ComicKind::Act, a->cutscene, act);
}

// The intro slide of an act plays once: when the first mission of that act is started (never again for the second mission, a retry, or a later visit).
// A save that already has stars in the act counts as "seen" (older save files have no record of it).
void App::enterLevel(const std::string& id) {
    const LevelDef* d = levels_.find(id);
    if (d && story_.loaded() && !save_.actSeen(d->act)) {
        bool hasStars = false;
        List<const LevelDef*> inAct = levels_.levelsOfAct(d->act);
        for (size_t i = 0; i < inAct.size(); ++i) if (save_.stars(inAct[i]->id) > 0) hasStars = true;
        if (!hasStars) { save_.markActSeen(d->act); save_.save(); startActScene(d->act, id); return; }
    }
    openMission(id);
}

void App::startFinale() {
    if (!story_.loaded()) { go(Scr::Map); return; }
    startComic(ComicKind::Finale);
}

void App::startCredits() {
    if (!story_.loaded()) { go(previewMode_ ? Scr::Preview : Scr::Map); return; }
    screen_ = Scr::Credits;
    screenAge_ = 0.0;
    creditsAge_ = 0.0;
    running_ = false;
}

void App::finishCredits() { go(previewMode_ ? Scr::Preview : Scr::Map); }

void App::comicFinished() {
    if (comic_.kind() == ComicKind::Finale) { startCredits(); return; }
    if (comic_.kind() == ComicKind::Flashback && chainIntro_) { chainIntro_ = false; float pos = comic_.dotPos(); startComic(ComicKind::Intro); comic_.setDots(3, 8, pos); return; }     // the flashback leads into the intro
    if (comic_.kind() == ComicKind::Act && !afterComicLevel_.empty()) { std::string id = afterComicLevel_; afterComicLevel_.clear(); openMission(id); return; }
    afterComicLevel_.clear();
    chainIntro_ = false;
    go(previewMode_ ? Scr::Preview : Scr::Map);
}

void App::back() {
    if (screen_ == Scr::Menu) win_.close();
    else if (screen_ == Scr::Credits) finishCredits();
    else if (screen_ == Scr::Notebook) go(nbFrom_);
    else if (screen_ == Scr::Play || screen_ == Scr::Result) go(Scr::Map);
    else { previewMode_ = false; go(Scr::Menu); }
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
        const float cx = (float)kW / 2.f;
        add(490.f, 392.f, 300.f, 46.f, "Start Campaign", "#start", true, true);
        add(490.f, 446.f, 300.f, 46.f, "Bob's Notebook", "#notebook", story_.loaded());
        add(490.f, 500.f, 300.f, 46.f, "Story", "#preview", story_.loaded());
        add(490.f, 554.f, 300.f, 46.f, "Options", "#cheats");
        add(24.f, 62.f, 56.f, 56.f, "Exit", "#exit");
        add(96.f, 62.f, 56.f, 56.f, "Help", "#help");
        add(cx + 230.f, 380.f, 230.f, 100.f, "Continue", "#start");                          // the continue card (same as Start Campaign)
        add(cx + 250.f, 560.f, 190.f, 130.f, "Black Market", "#shop");
    } else if (screen_ == Scr::Preview) {                                                       // the story list: nine posters (3 x 3) + Main menu
        for (int i = 0; i < 9; ++i) {
            sf::FloatRect r = storyPoster(i);
            add(r.left, r.top, r.width, r.height, "scene", "#pv" + std::to_string(i + 1), story_.loaded());
        }
        add(40.f, 716.f, 180.f, 44.f, "Main menu", "#back");
    } else if (screen_ == Scr::Notebook) {
        for (size_t i = 0; i < levels_.campaign().size(); ++i) add(1196.f, 120.f + 50.f * (float)i, 64.f, 44.f, levels_.campaign()[i].id, "#nb" + std::to_string(i));        // the index tabs
        add(40.f, 716.f, 180.f, 44.f, "Back", "#back");
    } else if (screen_ == Scr::Credits) {
    } else if (screen_ == Scr::Instructions || screen_ == Scr::Cheats) {
        add(40.f, 706.f, 180.f, 48.f, "Back", "#back");
    } else if (screen_ == Scr::Shop) {
        for (int i = 0; i < ShopItem::Count; ++i) {
            sf::FloatRect r = shopCard(i);
            std::string label = save_.owns(i) ? "Owned" : save_.canBuy(i) ? "Buy for " + std::to_string(SaveManager::price(i)) + (SaveManager::paysInStars(i) ? " stars" : " gems")
                              : "Need " + std::to_string(SaveManager::price(i) - (SaveManager::paysInStars(i) ? save_.starsAvailable() : save_.gems())) + " more " + (SaveManager::paysInStars(i) ? "stars" : "gems");
            add(r.left + 30.f, r.top + r.height - 70.f, r.width - 60.f, 48.f, label, "#buy" + std::to_string(i), save_.canBuy(i), save_.canBuy(i));
            if (i == ShopItem::CityPass) continue;
            int n = i == ShopItem::Outfit ? ShopItem::OutfitStyles : ShopItem::TorchStyles;
            for (int k = 0; k < n; ++k) { sf::Vector2f c = shopSwatch(i, k); add(c.x - 22.f, c.y - 22.f, 44.f, 44.f, "", "#sw" + std::to_string(i) + std::to_string(k)); }
        }
        add(540.f, 710.f, 200.f, 44.f, "Main menu", "#back");
    } else if (screen_ == Scr::Map && !lockedId_.empty()) {
        add(404.f, 542.f, 250.f, 50.f, "Go to mission " + levels_.campaign()[(size_t)currentMission()].id, "#lockgo", true, true);
        add(670.f, 542.f, 206.f, 50.f, "Close", "#lockx");
    } else if (screen_ == Scr::Map) {
        add(1060.f, 14.f, 190.f, 40.f, "Main menu", "#back");
        add(850.f, 14.f, 190.f, 40.f, "Notebook", "#notebook", story_.loaded());
        for (int a = 1; a <= 5; ++a) {                                  // one round badge per mission, on the city route
            List<const LevelDef*> ls = levels_.levelsOfAct(a);
            for (int k = 0; k < (int)ls.size(); ++k) {
                sf::Vector2f p = mapNode(a, k);
                add(p.x - 42.f, p.y - 42.f, 84.f, 84.f, ls[k]->id, ls[k]->id, unlocked(ls[k]->id));
            }
        }
    } else if (screen_ == Scr::Play && level_ && hintOpen_) {
        // (no buttons: while the hint is open a click anywhere, or Esc / H, closes it)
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
        add(500.f, 726.f, 150.f, 40.f, "Hint", "#hint", playing);
        add(1100.f, 726.f, 160.f, 40.f, "Campaign map", "#map");
    } else if (screen_ == Scr::Result && level_ && newPageOpen_ && screenAge_ > 1.8) {
        add(540.f, 664.f, 200.f, 56.f, "Continue", "#pagex", true, true);
    } else if (screen_ == Scr::Result && level_) {
        const LevelDef* nx = levels_.next(levelId_);
        bool won = level_->status == LevelStatus::Won;
        const float cx = (float)kW / 2.f;
        if (won) {                                                             // navy-and-gold plates in a row at the bottom
            add(cx - 340.f, (float)kH - 70.f, 200.f, 48.f, "Campaign map", "#map");
            if (nx) add(cx - 110.f, (float)kH - 76.f, 220.f, 56.f, "Next mission", "#next", true, true);
            else add(cx - 110.f, (float)kH - 76.f, 220.f, 56.f, "Finale", "#finale", story_.loaded(), true);
            add(cx + 140.f, (float)kH - 70.f, 200.f, 48.f, "Retry", "#retry");
        } else {                                                                 // BUSTED: plates in a row, like WELL DONE
            add(cx - 340.f, (float)kH - 70.f, 200.f, 48.f, "Campaign map", "#map");
            add(cx - 110.f, (float)kH - 76.f, 220.f, 56.f, "Retry", "#retry", true, true);
            add(cx + 140.f, (float)kH - 70.f, 200.f, 48.f, "Next mission", "#next", false);
        }
    }
    return out;
}

void App::drawButtons(sf::Vector2f mouse) {
    List<Button> bs = buttons();
    if (screen_ == Scr::Map) {
        // level cards are drawn by drawMap; only the back button here
        for (int i = 0; i < (int)bs.size(); ++i)
            if (bs[i].id == "#back" || bs[i].id == "#notebook") Ui::plank(win_, fonts_, bs[i].rect, bs[i].label, bs[i].enabled && bs[i].contains(mouse), false, 20);
        return;
    }
    if (screen_ == Scr::Shop) {                                                             // navy-and-gold plates (the colour swatches are drawn by drawShop)
        for (int i = 0; i < (int)bs.size(); ++i) {
            if (bs[i].id.compare(0, 3, "#sw") == 0) continue;
            Ui::plank(win_, fonts_, bs[i].rect, bs[i].label, bs[i].enabled && bs[i].contains(mouse), bs[i].highlight, bs[i].rect.height >= 48.f ? 20 : 18, bs[i].enabled);
        }
        return;
    }
    if (screen_ == Scr::Play) {                                                             // navy-and-gold plates
        for (int i = 0; i < (int)bs.size(); ++i) Ui::plank(win_, fonts_, bs[i].rect, bs[i].label, bs[i].enabled && bs[i].contains(mouse), false, bs[i].rect.height >= 40.f ? 18 : 16, bs[i].enabled);
        return;
    }
    for (int i = 0; i < (int)bs.size(); ++i) {
        if (screen_ == Scr::Shop && bs[i].id.compare(0, 3, "#sw") == 0) continue;
        if (screen_ == Scr::Notebook && bs[i].id.size() == 4 && bs[i].id.compare(0, 3, "#nb") == 0) continue;     // the notebook rows are drawn by drawNotebook           // the colour swatches are drawn by drawShop
        bs[i].draw(win_, fonts_, mouse);
    }
}

// ---------------------------------------------------------------------------------------------------------------------------
// input
// ---------------------------------------------------------------------------------------------------------------------------
void App::handle(const sf::Event& e) {
    if (e.type == sf::Event::Closed) { win_.close(); return; }
    if (e.type == sf::Event::Resized) { applyView(); return; }
    if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::F11 || (e.key.code == sf::Keyboard::F && e.key.system))) { toggleFullscreen(); return; }
    if (e.type == sf::Event::KeyPressed && screen_ != Scr::Play && screen_ != Scr::Result && e.key.code >= sf::Keyboard::F1 && e.key.code <= sf::Keyboard::F7) {
        previewScene((int)(e.key.code - sf::Keyboard::F1) + 1);                     // F1..F7: preview a story scene without playing the game
        return;
    }
    if (screen_ == Scr::Credits) {                                 // any key or click leaves the credits
        if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Space || e.key.code == sf::Keyboard::Return)) finishCredits();
        else if (e.type == sf::Event::MouseButtonPressed) finishCredits();
        return;
    }
    if (screen_ == Scr::Comic) {                                   // the comic has its own keys: next panel, skip
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) { chainIntro_ = false; comic_.skip(); }       // Esc leaves the whole story
            else if (e.key.code == sf::Keyboard::M) sound_.toggleMute();
            else if (e.key.code == sf::Keyboard::C && comic_.kind() != ComicKind::Act) { introGrade_ = (introGrade_ + 1) % IntroGrade::Count; comic_.setGrade(introGrade_); }       // try the next colour grade live
            else if (e.key.code == sf::Keyboard::Space || e.key.code == sf::Keyboard::Right || e.key.code == sf::Keyboard::Return) comic_.advance();
        } else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (comic_.skipHit(logical(e.mouseButton.x, e.mouseButton.y))) { chainIntro_ = false; comic_.skip(); }
            else comic_.advance();
        }
        return;
    }
    if (e.type == sf::Event::KeyPressed && (screen_ == Scr::Menu || screen_ == Scr::Map || screen_ == Scr::Cheats || (screen_ == Scr::Play && level_)) && cheatKey(e.key.code)) return;
    if (e.type == sf::Event::KeyPressed) {
        if (e.key.code == sf::Keyboard::Escape) { if (fullscreen_) toggleFullscreen(); else if (!lockedId_.empty()) lockedId_.clear(); else if (hintOpen_) hintOpen_ = false; else back(); }
        else if (e.key.code == sf::Keyboard::M) sound_.toggleMute();
        else if (e.key.code == sf::Keyboard::F8 && screen_ != Scr::Play) go(Scr::Cheats);
        else if (screen_ == Scr::Play && e.key.code == sf::Keyboard::Space) press("#step");
        else if (screen_ == Scr::Play && e.key.code == sf::Keyboard::R) press("#restart");
        else if (screen_ == Scr::Play && e.key.code == sf::Keyboard::H) press(hintOpen_ ? "#hintx" : "#hint");
        return;
    }
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
        click(logical(e.mouseButton.x, e.mouseButton.y));
}

void App::click(sf::Vector2f p) {
    if (screen_ == Scr::Play && hintOpen_) { hintOpen_ = false; sound_.play(Sfx::Click); return; }        // the hint popup closes on any click
    List<Button> bs = buttons();
    for (int i = 0; i < (int)bs.size(); ++i) {
        if (!bs[i].contains(p)) continue;
        if (!bs[i].enabled) {
            sound_.play(Sfx::Locked);
            if (screen_ == Scr::Map && levels_.find(bs[i].id)) { lockedId_ = bs[i].id; lockAge_ = 0.0; }          // explain why: the padlock popup
            return;
        }
        sound_.play(Sfx::Click);
        press(bs[i].id);
        return;
    }
    if (screen_ == Scr::Map && !lockedId_.empty()) { lockedId_.clear(); return; }                              // a click outside the padlock popup closes it
    if (screen_ == Scr::Play && level_ && canvasRect().contains(p) && level_->status == LevelStatus::Playing) {
        int v = GraphRenderer::hitVertex(level_->graph(), graphRect(), p);
        if (v >= 0) { level_->clickVertex(v); afterAction(); return; }
        int e = GraphRenderer::hitEdge(level_->graph(), graphRect(), p);
        if (e >= 0) { level_->clickEdge(e); afterAction(); }
    }
}

void App::press(const std::string& id) {
    if (id == "#lockx") lockedId_.clear();
    else if (id == "#lockgo") { lockedId_.clear(); enterLevel(levels_.campaign()[(size_t)currentMission()].id); }
    else if (id == "#pagex") { if (newPageOpen_) pageFly_ = 0.0; newPageOpen_ = false; }
    else if (id == "#hint") { if (level_ && level_->status == LevelStatus::Playing) { hintOpen_ = true; running_ = false; sound_.play(Sfx::Hint); } }
    else if (id == "#hintx") hintOpen_ = false;
    else if (id == "#start") { if (story_.loaded() && save_.totalStars() == 0) startStory(); else go(Scr::Map); }   // the story (flashback + intro) plays on a fresh game
    else if (id == "#intro") startStory();
    else if (id == "#preview") { previewMode_ = true; go(Scr::Preview); }
    else if (id == "#shop") go(Scr::Shop);
    else if (id == "#notebook") { nbFrom_ = screen_; if (nbSel_ < 0) nbSel_ = 0; go(Scr::Notebook); }
    else if (id == "#finale") startFinale();
    else if (screen_ == Scr::Notebook && id.size() >= 4 && id.compare(0, 3, "#nb") == 0) { int ns = std::atoi(id.c_str() + 3); if (ns != nbSel_) nbTurn_ = 0.0; nbSel_ = ns; }
    else if (id == "#cheats") go(Scr::Cheats);
    else if (screen_ == Scr::Shop && id.size() == 5 && id.compare(0, 4, "#buy") == 0) {
        int item = id[4] - '0';
        if (save_.buy(item)) {
            save_.save();
            sound_.play(Sfx::Sting);
            coinAge_ = 0.0; coinCard_ = item;
            shopSay(item == ShopItem::CityPass ? "City Pass bought: every mission is open!" : item == ShopItem::Outfit ? "New outfits unlocked: pick one below!" : "Torch colours unlocked: pick one below!", true);
        } else shopSay("Not enough yet: earn more stars in the campaign.", false);
    }
    else if (screen_ == Scr::Shop && id.size() == 5 && id.compare(0, 3, "#sw") == 0) {
        int item = id[3] - '0', k = id[4] - '0';
        if (!save_.owns(item)) { sound_.play(Sfx::Locked); shopSay(std::string("Buy the ") + (item == ShopItem::Outfit ? "outfits" : "torch colours") + " first.", false); }
        else { if (item == ShopItem::Outfit) save_.equipOutfit(k); else save_.equipTorch(k); save_.save(); }
    }
    else if (screen_ == Scr::Preview && id.size() == 4 && id.compare(0, 3, "#pv") == 0) previewScene(id[3] - '0');
    else if (id == "#help") go(Scr::Instructions);
    else if (id == "#exit") win_.close();
    else if (id == "#back" || id == "#map") { if (id == "#back") back(); else go(Scr::Map); }
    else if (id == "#retry" || id == "#restart") startLevel(levelId_);
    else if (id == "#next") { const LevelDef* nx = levels_.next(levelId_); if (nx && unlocked(nx->id)) enterLevel(nx->id); }
    else if (id == "#run") { if (level_ && level_->status == LevelStatus::Playing) { running_ = !running_; runTimer_ = 0.0; } }
    else if (id == "#step") { if (level_ && level_->status == LevelStatus::Playing) { running_ = false; level_->step(); afterAction(); } }
    else if (screen_ == Scr::Map && levels_.find(id)) { if (unlocked(id)) enterLevel(id); }
    else if (screen_ == Scr::Play && level_ && !hintOpen_) { level_->pressButton(id); afterAction(); }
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
    if (screen_ == Scr::Credits) creditsAge_ += dt;
    {   // the music mood follows the act being played; a quiet siren under the chase (act 2) and whenever the heat is nearly full
        int mood = 0;
        bool siren = false;
        if ((screen_ == Scr::Play || screen_ == Scr::Result) && level_) {
            mood = level_->def.act;
            bool hot = level_->score.capacity > 0 && level_->score.heat * 10 >= level_->score.capacity * 8;
            siren = screen_ == Scr::Play && level_->status == LevelStatus::Playing && (mood == 2 || hot);
        } else if (screen_ == Scr::Credits) mood = 5;
        sound_.setMood(mood);
        sirenNow_ = siren;
    }
    if (!lockedId_.empty()) lockAge_ += dt;
    if (screen_ == Scr::Notebook) nbTurn_ += dt;
    if (pageFly_ >= 0.0) { pageFly_ += dt; if (pageFly_ > 0.8) pageFly_ = -1.0; }
    bannerAge_ += dt; shopToastAge_ += dt; coinAge_ += dt;
    if (screen_ == Scr::Play && level_ && level_->status == LevelStatus::Playing) level_->tickCheats(dt);
    if (screen_ == Scr::Comic) {
        if (comic_.update(dt)) comicFinished();
        for (int s = comic_.takeSfx(); s >= 0; s = comic_.takeSfx()) sound_.play(s);
        return;
    }
    if (screen_ == Scr::Map) {                                                      // Bob walks to the mission he is up to
        int cur = currentMission();
        const LevelDef& d = levels_.campaign()[(size_t)cur];
        sf::Vector2f target = mapBobSpot(d);
        if (mapBobX_ < 0.f) { mapBobX_ = target.x; mapBobY_ = target.y; }
        float dx = target.x - mapBobX_, dy = target.y - mapBobY_, dist = std::sqrt(dx * dx + dy * dy);
        float step = (float)(dt * 230.0);
        if (dist <= step) { mapBobX_ = target.x; mapBobY_ = target.y; }
        else { mapBobX_ += dx / dist * step; mapBobY_ += dy / dist * step; }
    }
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
            if (dev_.active()) { if (e.type == sf::Event::Closed) win_.close(); else if (e.type == sf::Event::Resized) applyView(); continue; }      // a script is playing: the real mouse and keyboard are ignored
#endif
            if (ok_) handle(e); else if (e.type == sf::Event::Closed) win_.close();
        }
#ifdef VH_DEV
        if (dev_.active()) { dev_.tick(*this); update(1.0 / 60.0); clock_.restart(); }       // fixed time step: every run looks the same
        else
#endif
        update(clock_.restart().asSeconds());
        win_.clear(sf::Color::Black);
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
    if (sirenNow_) sound_.setSiren(true);                           // (beginFrame() has just cleared the request)
    sf::Vector2f mouse = win_.mapPixelToCoords(sf::Mouse::getPosition(win_));
#ifdef VH_DEV
    if (dev_.active()) mouse = dev_.mouse();
#endif
    if (screen_ == Scr::Menu) drawMenu(mouse);
    else if (screen_ == Scr::Instructions) drawInstructions(mouse);
    else if (screen_ == Scr::Map) drawMap(mouse);
    else if (screen_ == Scr::Play) drawPlay(mouse);
    else if (screen_ == Scr::Comic) comic_.draw(win_, fonts_, logo_, mouse, time_);
    else if (screen_ == Scr::Preview) drawPreview(mouse);
    else if (screen_ == Scr::Shop) drawShop(mouse);
    else if (screen_ == Scr::Notebook) drawNotebook(mouse);
    else if (screen_ == Scr::Credits) drawCredits(mouse);
    else if (screen_ == Scr::Cheats) drawCheatList(mouse);
    else drawResult(mouse);
    drawBanner();
    // quick fade-in after every screen change (the comic fades by itself)
    if (screenAge_ < 0.35 && screen_ != Scr::Comic) {
        sf::RectangleShape veil(sf::Vector2f((float)kW, (float)kH));
        veil.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(255.0 * (1.0 - screenAge_ / 0.35))));
        win_.draw(veil);
    }
}


void App::drawPreview(sf::Vector2f mouse) { drawStoryList(mouse); }

void App::drawStars(sf::Vector2f c, int stars, float size) {
    for (int i = 0; i < 3; ++i) {
        sf::Color fill = i < stars ? Theme::Gold() : sf::Color(70, 66, 80);
        drawStar(win_, sf::Vector2f(c.x + (i - 1) * size * 2.1f, c.y), size, fill, 0.f, Theme::Ink(), 2.f);
    }
}

// the heat meter: a siren, ten segments that fill (green, amber, red) and the numbers
void App::drawHeatBar(float x, float y, float w) {
    const ScoreState& s = level_->score;
    float frac = s.capacity > 0 ? (float)s.heat / (float)s.capacity : 1.f;
    if (frac > 1.f) frac = 1.f;
    sf::Vector2f sc(x + 14.f, y + 11.f);
    bool red = frac >= 0.8f && std::fmod(time_, 0.6) < 0.3;
    sf::CircleShape dome(11.f, 20);
    dome.setOrigin(11.f, 11.f);
    dome.setPosition(sc);
    dome.setFillColor(frac < 0.5f ? sf::Color(90, 200, 120) : frac < 0.8f ? sf::Color(250, 190, 60) : (red ? sf::Color(255, 70, 70) : sf::Color(170, 40, 50)));
    dome.setOutlineThickness(2.f);
    dome.setOutlineColor(Theme::Ink());
    win_.draw(dome);
    drawRoundRect(win_, sf::FloatRect(x + 4.f, y + 22.f, 20.f, 5.f), 2.f, sf::Color(120, 120, 150), Theme::Ink(), 1.5f);
    drawText(win_, fonts_.hud(), "HEAT", x + 34.f, y - 4.f, 20, Theme::Gold());
    float bx = x + 92.f, bw = w;
    drawRoundRect(win_, sf::FloatRect(bx, y, bw, 24.f), 8.f, sf::Color(14, 12, 40), Theme::Ink(), 2.f);
    const int seg = 20;
    for (int i = 0; i < seg; ++i) {
        float k = (float)(i + 1) / (float)seg;
        if (k > frac + 0.001f) break;
        sf::Color c = k < 0.5f ? sf::Color(90, 200, 120) : k < 0.8f ? sf::Color(250, 190, 60) : sf::Color(240, 70, 70);
        drawRoundRect(win_, sf::FloatRect(bx + 3.f + (float)i * (bw - 6.f) / (float)seg, y + 3.f, (bw - 6.f) / (float)seg - 2.f, 18.f), 2.f, c, sf::Color::Transparent, 0.f);
    }
    drawInkText(win_, fonts_.ui(), std::to_string(s.heat) + " / " + std::to_string(s.capacity), bx + bw / 2.f, y + 1.f, 17, Theme::Text(), 2.f, true);
}

// the state panel as a page of Bob's notebook: cream ruled paper, a red margin, blue pen
void App::drawStateNotebook(sf::FloatRect pr) {
    drawRoundRect(win_, sf::FloatRect(pr.left + 4.f, pr.top + 5.f, pr.width, pr.height), 10.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
    drawRoundRect(win_, pr, 10.f, sf::Color(244, 236, 214), sf::Color(120, 100, 80), 3.f);
    for (int i = 0; i < 14; ++i) { sf::CircleShape r(6.f, 14); r.setOrigin(6.f, 6.f); r.setPosition(pr.left + 12.f, pr.top + 30.f + (float)i * 34.f); r.setFillColor(sf::Color(60, 44, 40)); win_.draw(r); }      // punched holes
    sf::RectangleShape margin(sf::Vector2f(2.f, pr.height - 12.f));
    margin.setPosition(pr.left + 34.f, pr.top + 6.f);
    margin.setFillColor(sf::Color(230, 150, 150));
    win_.draw(margin);
    drawText(win_, fonts_.ui(), "STATE", pr.left + 48.f, pr.top + 8.f, 24, sf::Color(190, 52, 60));
    float y = pr.top + 44.f;
    std::string ph = level_->phaseTitle();
    if (!ph.empty()) y = drawWrapped(win_, fonts_.symbols, ph, pr.left + 48.f, y, 16, sf::Color(46, 40, 92), pr.width - 64.f, 3.f) + 8.f;
    for (float ly = y + 15.f; ly < pr.top + pr.height - 8.f; ly += 16.f) { sf::RectangleShape l(sf::Vector2f(pr.width - 48.f, 1.f)); l.setPosition(pr.left + 40.f, ly); l.setFillColor(sf::Color(170, 190, 220)); win_.draw(l); }       // the ruled lines start under the title and match the text lines
    List<std::string> lines = level_->panel();
    for (int i = 0; i < (int)lines.size(); ++i) {
        if (y > pr.top + pr.height - 24.f) { drawText(win_, fonts_.regular, "...", pr.left + 48.f, y, 15, sf::Color(110, 100, 120)); break; }
        if (lines[i].empty()) { y += 6.f; continue; }
        y = drawWrapped(win_, fonts_.regular, lines[i], pr.left + 48.f, y, 14, sf::Color(40, 44, 110), pr.width - 64.f, 1.f) + 1.f;
    }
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
    const ScoreState& sc = level_->score;
    drawHeatBar(450.f, 20.f, 250.f);
    {
        auto chip = [&](float x, const std::string& label, const std::string& value) {
            float w = textWidth(fonts_.ui(), label, 14) + textWidth(fonts_.ui(), value, 18) + 30.f;
            drawRoundRect(win_, sf::FloatRect(x, 17.f, w, 30.f), 10.f, sf::Color(14, 12, 40), sf::Color(200, 160, 60), 2.f);
            drawText(win_, fonts_.ui(), label, x + 10.f, 22.f, 14, Theme::Dim());
            drawText(win_, fonts_.ui(), value, x + 18.f + textWidth(fonts_.ui(), label, 14), 20.f, 18, Theme::Gold());
            return x + w + 8.f;
        };
        float cxp = chip(850.f, "MISTAKES ", std::to_string(sc.mistakes));
        if (sc.routeLevel) chip(cxp, "ROUTE ", std::to_string(sc.routeCost) + " / " + std::to_string(sc.optimal));
    }
    if (sc.cheated) drawText(win_, fonts_.symbols, sc.ghostLeft > 0.0 ? "CHEAT: ghost " + std::to_string((int)sc.ghostLeft + 1) + " s (max 1 star)" : std::string("CHEAT used: max 1 star"), 850.f, 50.f, 14, Theme::Warning());
    else if (sc.assisted) drawText(win_, fonts_.symbols, "Assisted: max 1 star", 850.f, 50.f, 14, Theme::Warning());
    else if (level_->roundNumber() > 0) drawText(win_, fonts_.symbols, "Round " + std::to_string(level_->roundNumber()), 850.f, 50.f, 14, Theme::Gold());
    if (level_->roundNumber() > 0 && sc.assisted) drawText(win_, fonts_.symbols, "Round " + std::to_string(level_->roundNumber()), 1100.f, 36.f, 14, Theme::Gold());

    // graph canvas: the world of the act (ground, props, patrollers) is the map the graph stands on
    drawPanel(win_, canvasRect(), sf::Color(16, 14, 34, 255), Theme::PanelEdge());
    PlayScene::backdrop(win_, fonts_, *level_, canvasRect(), time_);
    drawRoundRect(win_, canvasRect(), 6.f, sf::Color::Transparent, Theme::PanelEdge(), 4.f);
    GraphRenderer::draw(win_, fonts_, *level_, graphRect(), mouse, time_);
    PlayScene::front(win_, fonts_, *level_, canvasRect(), time_);
    GraphRenderer::drawLegend(win_, fonts_, 34.f, 548.f);
    drawPursuit(sf::FloatRect(690.f, 542.f, 164.f, 30.f));

    // state panel
    sf::FloatRect pr(880.f, 74.f, 380.f, 500.f);
    drawStateNotebook(pr);

    // mission text and feedback
    drawRoundRect(win_, sf::FloatRect(20.f, 584.f, 1240.f, 84.f), 10.f, sf::Color(14, 14, 40, 240), sf::Color(200, 160, 60), 3.f);
    float ty = drawWrapped(win_, fonts_.regular, level_->objective(), 34.f, 590.f, 16, Theme::Text(), 1210.f, 3.f);
    if (!level_->message.empty())
        drawWrapped(win_, fonts_.symbols, level_->message, 34.f, ty + 4.f, 15, level_->messageIsError ? Theme::Error() : Theme::Ok(), 1210.f, 3.f);
    if (endTimer_ >= 0.0) {
        bool won = level_->status == LevelStatus::Won;
        drawRole(win_, fonts_, TypeRole::Victory, won ? "MISSION CLEARED" : "ALARM! BUSTED", 440.f, 250.f, 60, true, won ? Theme::Gold() : Theme::Red());
    }
    drawButtons(mouse);
    if (hintOpen_) drawHintPopup(mouse);                                                       // the hint card
}

