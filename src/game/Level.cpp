#include "../core/Algo.h"
#include "../core/Box.h"
#include "Level.h"
#include "LevelTypes.h"

void Level::step(int n) {
    if (status != LevelStatus::Playing) return;
    score.steps += n;
    if (!ghost()) score.alarm += n;                 // ghost mode: the guards cannot see you
    if (score.alarmFull()) lose("The alarm meter is full - the guards caught you!");
}

void Level::penalty(int alarm, int points, const std::string& why) {
    if (status != LevelStatus::Playing) return;
    score.penalties++;
    int added = ghost() ? 0 : alarm;
    score.alarm += added;
    score.penaltyPoints += points;
    message = why + "  (+" + std::to_string(added) + " alarm" + (ghost() ? " - ghost mode" : "") +
              (points ? ", -" + std::to_string(points) + " points" : std::string()) + ")";
    messageIsError = true;
    if (score.alarmFull()) lose("The alarm meter is full - the guards caught you!");
}

void Level::activateCheat(int code) {
    if (code == CheatCode::Ghost) cheat.ghostLeft = CheatInfo::kDuration;
    else if (code == CheatCode::Freeze) cheat.freezeLeft = CheatInfo::kDuration;
    else if (code == CheatCode::Master) { cheat.master = true; hintsAllowed = true; }   // opens hints / autopilot even in the boss
    else if (code == CheatCode::Eye) cheat.eye = true;
    else return;
    cheat.used = true;
}

void Level::win(const std::string& text) {
    if (status != LevelStatus::Playing) return;
    status = LevelStatus::Won;
    if (!text.empty()) winText = text;
    if (message.empty() || messageIsError) { message = "Vault cracked!"; messageIsError = false; }
    addEvent(EventType::DONE, -1, -1, 0, 0, "level complete");
}

void Level::lose(const std::string& why) {
    if (status != LevelStatus::Playing) return;
    status = LevelStatus::Lost;
    message = why;
    messageIsError = true;
}

void Level::addEvent(int t, int a, int b, int c, int d, const std::string& text) {
    Event e;
    e.type = t; e.a = a; e.b = b; e.c = c; e.d = d; e.text = text;
    log.add(e);
}

Box<Level> createLevel(const LevelDef& def) {
    Box<Level> l;
    if ((l = createAct1Level(def))) return l;
    if ((l = createAct2Level(def))) return l;
    if ((l = createAct3Level(def))) return l;
    if ((l = createAct4Level(def))) return l;
    return nullptr;
}
