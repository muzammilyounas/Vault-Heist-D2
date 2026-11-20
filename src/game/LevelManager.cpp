#include "../core/Algo.h"
#include "../core/Box.h"
#include "LevelManager.h"
#include <fstream>
#include <stdexcept>

bool LevelManager::loadFile(const std::string& path, std::string& error) {
    try {
        Json root = Json::parseFile(path);
        int act = root.getInt("act", 0);
        std::string actTitle = root.getString("actTitle", "");
        const Json& levels = root["levels"];
        if (levels.type != Json::Type::Array) throw std::runtime_error(path + ": missing \"levels\" array");
        int order = 0;
        for (auto& lv : levels.arr) {
            LevelDef d;
            d.id = lv.getString("id", "");
            d.act = lv.getInt("act", act);
            d.order = lv.getInt("order", order++);
            d.actTitle = actTitle;
            d.title = lv.getString("title", d.id);
            d.mission = lv.getString("mission", "");
            d.concept_ = lv.getString("concept", "");
            d.type = lv.getString("type", "");
            d.seed = (unsigned)lv.getInt("seed", 1);
            d.params = lv;
            if (d.id.empty() || d.type.empty()) throw std::runtime_error(path + ": every level needs \"id\" and \"type\"");
            // validate by constructing it once
            if (!createLevel(d)) throw std::runtime_error(path + ": unknown level type \"" + d.type + "\" in " + d.id);
            if (find(d.id)) throw std::runtime_error(path + ": duplicate level id " + d.id);
            if (lv.getBool("endless", false)) endless_.push_back(d);
            else campaign_.push_back(d);
        }
        sortCampaign();
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

bool LevelManager::loadFolder(const std::string& dir, std::string& error) {
    // Level files are named act1.json, act2.json, ... act99.json (gaps allowed).
    // Each existing file is loaded in that order.
    int found = 0;
    for (int i = 1; i <= 99; ++i) {
        std::string path = dir + "/act" + std::to_string(i) + ".json";
        std::ifstream probe(path);
        if (!probe) continue;
        probe.close();
        ++found;
        if (!loadFile(path, error)) return false;
    }
    if (found == 0 || campaign_.empty()) { error = "no level files (act1.json ...) found in " + dir; return false; }
    return true;
}

void LevelManager::sortCampaign() {
    // insertion sort by (act, order)
    for (size_t i = 1; i < campaign_.size(); ++i)
        for (size_t j = i; j > 0; --j) {
            auto& a = campaign_[j - 1];
            auto& b = campaign_[j];
            if (a.act > b.act || (a.act == b.act && a.order > b.order)) swapVals(a, b);
            else break;
        }
}

const LevelDef* LevelManager::find(const std::string& id) const {
    for (auto& d : campaign_) if (d.id == id) return &d;
    for (auto& d : endless_) if (d.id == id) return &d;
    return nullptr;
}

const LevelDef* LevelManager::next(const std::string& id) const {
    for (size_t i = 0; i + 1 < campaign_.size(); ++i)
        if (campaign_[i].id == id) return &campaign_[i + 1];
    return nullptr;
}

List<int> LevelManager::acts() const {
    List<int> v;
    for (auto& d : campaign_)
        if (v.empty() || v.back() != d.act) v.push_back(d.act);
    return v;
}

std::string LevelManager::actTitle(int act) const {
    for (auto& d : campaign_) if (d.act == act) return d.actTitle;
    return "";
}

List<const LevelDef*> LevelManager::levelsOfAct(int act) const {
    List<const LevelDef*> v;
    for (auto& d : campaign_) if (d.act == act) v.push_back(&d);
    return v;
}

Box<Level> LevelManager::create(const std::string& id) const {
    const LevelDef* d = find(id);
    return d ? createLevel(*d) : nullptr;
}
