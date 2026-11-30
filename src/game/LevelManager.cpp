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
            d.params = lv;
            if (d.id.empty() || d.type.empty()) throw std::runtime_error(path + ": every level needs \"id\" and \"type\"");
            if (!createLevel(d)) throw std::runtime_error(path + ": unknown level type \"" + d.type + "\" in " + d.id);
            if (find(d.id)) throw std::runtime_error(path + ": duplicate level id " + d.id);
            campaign_.push_back(d);
        }
        // insertion sort by (act, order)
        for (size_t i = 1; i < campaign_.size(); ++i)
            for (size_t j = i; j > 0; --j) {
                auto& a = campaign_[j - 1];
                auto& b = campaign_[j];
                if (a.act > b.act || (a.act == b.act && a.order > b.order)) swapVals(a, b);
                else break;
            }
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

bool LevelManager::loadFolder(const std::string& dir, std::string& error) {
    int found = 0;
    for (int i = 1; i <= 9; ++i) {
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

const LevelDef* LevelManager::find(const std::string& id) const {
    for (auto& d : campaign_) if (d.id == id) return &d;
    return nullptr;
}

int LevelManager::indexOf(const std::string& id) const {
    for (size_t i = 0; i < campaign_.size(); ++i) if (campaign_[i].id == id) return (int)i;
    return -1;
}

const LevelDef* LevelManager::next(const std::string& id) const {
    int i = indexOf(id);
    return (i >= 0 && (size_t)i + 1 < campaign_.size()) ? &campaign_[i + 1] : nullptr;
}

List<int> LevelManager::acts() const {
    List<int> a;
    for (auto& d : campaign_) if (a.empty() || a.back() != d.act) a.push_back(d.act);
    return a;
}

std::string LevelManager::actTitle(int act) const {
    for (auto& d : campaign_) if (d.act == act) return d.actTitle;
    return "";
}

List<const LevelDef*> LevelManager::levelsOfAct(int act) const {
    List<const LevelDef*> out;
    for (auto& d : campaign_) if (d.act == act) out.push_back(&d);
    return out;
}

Box<Level> LevelManager::create(const std::string& id) const {
    const LevelDef* d = find(id);
    if (!d) return Box<Level>();
    return createLevel(*d);
}
