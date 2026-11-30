#include "StoryManager.h"
#include <stdexcept>
#include "Json.h"

bool StoryManager::loadFile(const std::string& path, std::string& error) {
    try {
        Json root = Json::parseFile(path);
        flashback_ = root["flashback"].asStringList();
        intro_ = root["intro"].asStringList();
        finale_ = root["finale"].asStringList();
        creditTitle_ = root["credits"].getString("title", "");
        credits_ = root["credits"]["lines"].asStringList();
        const Json& acts = root["acts"];
        for (size_t i = 0; i < acts.size(); ++i) {
            ActStory a;
            a.act = acts[i].getInt("act", 0);
            a.cutscene = acts[i]["cutscene"].asStringList();
            a.taunt = acts[i].getString("taunt", "");
            acts_.push_back(a);
        }
        const Json& ms = root["missions"];
        for (size_t i = 0; i < ms.size(); ++i) {
            MissionStory m;
            m.id = ms[i].getString("id", "");
            m.bob = ms[i].getString("bob", "");
            m.dispatch = ms[i].getString("dispatch", "");
            m.win = ms[i].getString("win", "");
            m.page.algorithm = ms[i]["notebook"].getString("algorithm", "");
            m.page.rule = ms[i]["notebook"].getString("rule", "");
            m.page.complexity = ms[i]["notebook"].getString("complexity", "");
            missions_.push_back(m);
        }
        loaded_ = true;
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        loaded_ = false;
        return false;
    }
}

const ActStory* StoryManager::act(int n) const {
    for (size_t i = 0; i < acts_.size(); ++i) if (acts_[i].act == n) return &acts_[i];
    return nullptr;
}

const MissionStory* StoryManager::mission(const std::string& id) const {
    for (size_t i = 0; i < missions_.size(); ++i) if (missions_[i].id == id) return &missions_[i];
    return nullptr;
}

namespace {
// a caption is fine when it is not empty and fits the caption bar
std::string badCaption(const std::string& what, const std::string& s, size_t maxLen) {
    if (s.empty()) return what + " is empty";
    if (s.size() > maxLen) return what + " is too long (" + std::to_string(s.size()) + " characters, at most " + std::to_string(maxLen) + ")";
    return "";
}
}  // namespace

std::string StoryManager::check(const LevelManager& levels) const {
    if (!loaded_) return "story file not loaded";
    std::string p;
    if (intro_.size() != 5) return "the intro needs exactly 5 panels, found " + std::to_string(intro_.size());
    if (finale_.size() != 5) return "the finale needs exactly 5 panels, found " + std::to_string(finale_.size());
    if (flashback_.size() != 3) return "the flashback needs exactly 3 panels, found " + std::to_string(flashback_.size());
    for (size_t i = 0; i < flashback_.size(); ++i) if (!(p = badCaption("flashback panel " + std::to_string(i + 1), flashback_[i], kMaxCaption)).empty()) return p;
    for (size_t i = 0; i < intro_.size(); ++i) if (!(p = badCaption("intro panel " + std::to_string(i + 1), intro_[i], kMaxCaption)).empty()) return p;
    for (size_t i = 0; i < finale_.size(); ++i) if (!(p = badCaption("finale panel " + std::to_string(i + 1), finale_[i], kMaxCaption)).empty()) return p;
    if (creditTitle_.empty() || credits_.empty()) return "the credits are empty";
    for (size_t i = 0; i < credits_.size(); ++i) if (credits_[i].empty()) return "an empty credits line";
    const List<int> actNumbers = levels.acts();
    for (size_t k = 0; k < actNumbers.size(); ++k) {
        const ActStory* a = act(actNumbers[k]);
        if (!a) return "act " + std::to_string(actNumbers[k]) + " has no story";
        if (a->cutscene.size() != 1) return "act " + std::to_string(a->act) + " needs exactly 1 cutscene caption (one intro slide per act)";
        for (size_t i = 0; i < a->cutscene.size(); ++i)
            if (!(p = badCaption("act " + std::to_string(a->act) + " cutscene line " + std::to_string(i + 1), a->cutscene[i], kMaxCaption)).empty()) return p;
        if (!(p = badCaption("act " + std::to_string(a->act) + " taunt", a->taunt, kMaxCaption)).empty()) return p;
    }
    for (size_t i = 0; i < levels.campaign().size(); ++i) {
        const std::string& id = levels.campaign()[i].id;
        const MissionStory* m = mission(id);
        if (!m) return "mission " + id + " has no story";
        if (!(p = badCaption("mission " + id + " Bob line", m->bob, 160)).empty()) return p;
        if (!(p = badCaption("mission " + id + " Dispatch line", m->dispatch, 160)).empty()) return p;
        if (!(p = badCaption("mission " + id + " win quip", m->win, 160)).empty()) return p;
        if (!(p = badCaption("mission " + id + " notebook algorithm", m->page.algorithm, 60)).empty()) return p;
        if (!(p = badCaption("mission " + id + " notebook rule", m->page.rule, 320)).empty()) return p;
        if (!(p = badCaption("mission " + id + " notebook complexity", m->page.complexity, 160)).empty()) return p;
        if (m->page.complexity.find("O(") == std::string::npos) return "mission " + id + ": the notebook complexity must contain an O( ) bound";
    }
    for (size_t i = 0; i < missions_.size(); ++i)
        if (!levels.find(missions_[i].id)) return "story entry " + missions_[i].id + " matches no mission";
    return "";
}
