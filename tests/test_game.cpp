// Tests of the game layer: the ten missions, heat meter, stars, validation and save file.  Headless: no GUI involved.
#include <cstdio>
#include "TestFramework.h"
#include "../src/game/LevelManager.h"
#include "../src/game/SaveManager.h"

namespace {

LevelManager& levels(vt::Ctx& c) { return *static_cast<LevelManager*>(c.shared); }

Box<Level> make(vt::Ctx& c, const char* id) { return levels(c).create(id); }

int play(Level& l) {                      // the perfect player
    int guard = 5000;
    while (l.status == LevelStatus::Playing && guard-- > 0)
        if (!l.autoPlay()) break;
    return l.actions;
}

// ------------------------------------------------------------------------------------------------------------- campaign
TEST(testCampaignShape) {
    LevelManager& m = levels(vt_ctx);
    CHECK_EQ(m.campaign().size(), (size_t)10);
    CHECK_EQ(m.acts().size(), (size_t)5);
    CHECK_EQ(m.campaign()[0].id, std::string("1.1"));
    CHECK_EQ(m.campaign()[9].id, std::string("5.2"));
    CHECK_EQ(m.levelsOfAct(3).size(), (size_t)2);
    CHECK(m.next("5.2") == nullptr);
    CHECK_EQ(m.next("1.1")->id, std::string("1.2"));
}

TEST(testEveryLevelPerfectPlayThreeStars) {
    LevelManager& m = levels(vt_ctx);
    for (size_t i = 0; i < m.campaign().size(); ++i) {
        Box<Level> l = m.create(m.campaign()[i].id);
        play(*l);
        CHECK_EQ(l->status, LevelStatus::Won);
        CHECK_EQ(l->score.mistakes, 0);
        CHECK_EQ(l->stars(), 3);
        CHECK(!l->winText.empty());
        CHECK(!l->reference.empty());
        CHECK(l->history.size() >= (size_t)3);
    }
}

TEST(testEveryLevelRunIsAnAssist) {
    LevelManager& m = levels(vt_ctx);
    for (size_t i = 0; i < m.campaign().size(); ++i) {
        Box<Level> l = m.create(m.campaign()[i].id);
        l->run();                                         // the Run button: the game plays the whole level
        CHECK_EQ(l->status, LevelStatus::Won);
        CHECK_EQ(l->stars(), 1);                          // an assisted level earns at most one star
    }
}

TEST(testRestartRestoresInitialState) {
    Box<Level> a = make(vt_ctx, "2.1");
    std::string before = a->objective();
    a->step();
    a->step();
    CHECK(a->actions > 0);
    Box<Level> b = make(vt_ctx, "2.1");                   // Restart = a fresh level from the same definition
    CHECK_EQ(b->actions, 0);
    CHECK_EQ(b->score.heat, 0);
    CHECK_EQ(b->objective(), before);
}

// ------------------------------------------------------------------------------------------------------------- scoring
TEST(testScoreRules) {
    ScoreState s;
    s.setRoute(10);
    CHECK_EQ(s.capacity, 17);                             // ceil(1.5 x 10) + 2
    CHECK_EQ(ScoreState::routeCapacity(7), 13);           // ceil(10.5) + 2
    s.routeCost = 10;
    CHECK_EQ(s.stars(true), 3);
    s.routeCost = 12; s.mistakes = 1;
    CHECK_EQ(s.stars(true), 2);                           // within 1.25 x (12.5), one mistake
    s.routeCost = 13;
    CHECK_EQ(s.stars(true), 1);                           // above 1.25 x
    s.routeCost = 10; s.mistakes = 2;
    CHECK_EQ(s.stars(true), 1);
    s.assisted = true; s.mistakes = 0;
    CHECK_EQ(s.stars(true), 1);
    CHECK_EQ(s.stars(false), 0);
    ScoreState t;                                         // selection level: no route formula
    t.setBudget(10, 2);
    CHECK_EQ(t.capacity, 10);
    CHECK_EQ(t.stars(true), 3);
    t.addMistake();
    CHECK_EQ(t.stars(true), 2);
    t.addMistake();
    CHECK_EQ(t.stars(true), 1);
    for (int i = 0; i < 3; ++i) t.addMistake();           // 5 mistakes x 2 = heat 10: budget exhausted
    CHECK_EQ(t.stars(true), 0);
}

TEST(testDijkstraHeatCapacityAndTravelCost) {
    Box<Level> l = make(vt_ctx, "2.1");
    CHECK_EQ(l->score.routeLevel, true);
    int opt = GraphAlgorithms::dijkstra(l->graph(), l->startVertex()).dist[l->goalVertex()];
    CHECK_EQ(l->score.optimal, opt);
    CHECK_EQ(l->score.capacity, (3 * opt + 1) / 2 + 2);
    play(*l);
    CHECK_EQ(l->score.routeCost, opt);                    // the route heat equals the reference optimal cost
    CHECK_EQ(l->score.heat, opt);
    CHECK_EQ(l->stars(), 3);
}

TEST(testDijkstraMistakesAndTwoStars) {
    Box<Level> l = make(vt_ctx, "2.1");
    l->clickVertex(5);                                    // F has no known distance yet
    CHECK_EQ(l->score.mistakes, 1);
    CHECK_EQ(l->score.heat, 2);
    CHECK(l->messageIsError);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK_EQ(l->stars(), 2);                              // optimal route, one mistake
    Box<Level> m = make(vt_ctx, "2.1");
    m->clickVertex(5); m->clickVertex(6);
    play(*m);
    CHECK_EQ(m->stars(), 1);                              // two mistakes
}

TEST(testDijkstraWrongRouteStreetIsMistake) {
    Box<Level> l = make(vt_ctx, "2.1");
    while (l->status == LevelStatus::Playing && l->score.routeCost == 0 && l->autoPlay()) {
        if (l->phaseTitle().find("Reconstruct") != std::string::npos) break;
    }
    CHECK(l->phaseTitle().find("Reconstruct") != std::string::npos);
    int heat = l->score.heat;
    l->clickVertex(7);                                    // the Airfield is not next to the Vault District
    CHECK_EQ(l->score.mistakes, 1);
    CHECK_EQ(l->score.heat, heat + 2);
}

TEST(testHeatExhaustionLosesLevel) {
    Box<Level> l = make(vt_ctx, "3.1");
    for (int i = 0; i < 20 && l->status == LevelStatus::Playing; ++i) l->pressButton("Reject");   // the first edge must be accepted
    CHECK_EQ(l->status, LevelStatus::Lost);
    CHECK_EQ(l->stars(), 0);
    CHECK(!l->autoPlay());                                // nothing more can be done: restart is needed
    Box<Level> fresh = make(vt_ctx, "3.1");
    CHECK_EQ(fresh->status, LevelStatus::Playing);
}

// ------------------------------------------------------------------------------------------------------------- level specific
TEST(testRepresentationLevelAnswers) {
    Box<Level> l = make(vt_ctx, "1.1");
    CHECK(l->panel().size() > 10);
    l->pressButton("9");                                  // first question is a degree: 9 is wrong
    CHECK_EQ(l->score.mistakes, 1);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK_EQ(l->stars(), 2);
}

TEST(testTraversalLevelFollowsRealBfsDfs) {
    Box<Level> l = make(vt_ctx, "1.2");
    l->clickVertex(4);                                    // BFS must start with the source A (front of the queue)
    CHECK_EQ(l->score.mistakes, 1);
    TraversalResult ref = GraphAlgorithms::bfs(l->graph(), 0);
    for (size_t i = 0; i < ref.order.size(); ++i) l->clickVertex(ref.order[i]);
    CHECK_EQ(l->score.mistakes, 1);                       // the whole BFS order was accepted
    CHECK(l->phaseTitle().find("Depth") != std::string::npos);
    l->clickVertex(3);                                    // D is not a neighbour of A (top of the stack)
    CHECK_EQ(l->score.mistakes, 2);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
}

TEST(testBellmanFordKeepsNegativeWeights) {
    Box<Level> l = make(vt_ctx, "2.2");
    List<int> before;
    for (int e = 0; e < l->graph().edgeCount(); ++e) before.push_back(l->graph().edge(e).weight);
    bool hasNegative = false;
    for (size_t i = 0; i < before.size(); ++i) if (before[i] < 0) hasNegative = true;
    CHECK(hasNegative);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK_EQ(l->stars(), 3);
    for (int e = 0; e < l->graph().edgeCount(); ++e) CHECK(l->graph().edge(e).weight >= -4);
    Box<Level> m = make(vt_ctx, "2.2");
    for (int e = 0; e < m->graph().edgeCount(); ++e) CHECK_EQ(m->graph().edge(e).weight, before[e]);
    CHECK_EQ(m->score.penalty, 2);                        // heat uses its own non-negative penalty
}

TEST(testBellmanFordPredictionAndCycleQuestion) {
    Box<Level> l = make(vt_ctx, "2.2");
    l->pressButton("Run pass");                           // nothing predicted, but distances do change: one mistake
    CHECK_EQ(l->score.mistakes, 1);
    while (l->phaseTitle().find("round 1") != std::string::npos && l->autoPlay()) {}
    CHECK(l->phaseTitle().find("round 2") != std::string::npos);
    int mistakes = l->score.mistakes;
    while (l->objective().find("negative cycle reachable") == std::string::npos && l->autoPlay()) {}   // play the passes of round 2
    CHECK(l->objective().find("negative cycle reachable") != std::string::npos);
    mistakes = l->score.mistakes;
    l->pressButton("No");                                 // a negative cycle IS reachable in round 2
    CHECK_EQ(l->score.mistakes, mistakes + 1);
}

TEST(testKruskalDecisionsAndMstWeight) {
    Box<Level> l = make(vt_ctx, "3.1");
    l->pressButton("Reject");                             // the cheapest edge joins two different sets: reject is wrong
    CHECK_EQ(l->score.mistakes, 1);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK(l->reference.find("39") != std::string::npos);
    Graph g = l->graph();
    CHECK_EQ(GraphAlgorithms::kruskal(g).total, (long long)39);
    CHECK_EQ(GraphAlgorithms::prim(g, 0).total, (long long)39);
}

TEST(testPrimRejectsNonCheapestAndNonCrossing) {
    Box<Level> l = make(vt_ctx, "3.2");
    l->clickEdge(10);                                     // E-F: neither end in the tree
    CHECK_EQ(l->score.mistakes, 1);
    l->clickEdge(1);                                      // A-C (6): crosses, but A-B (2) is cheaper
    CHECK_EQ(l->score.mistakes, 2);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
}

TEST(testTopoSortRules) {
    Box<Level> l = make(vt_ctx, "4.1");
    l->clickVertex(2);                                    // C still waits for A and B
    CHECK_EQ(l->score.mistakes, 1);
    l->pressButton("Impossible");                         // round 1 is a DAG
    CHECK_EQ(l->score.mistakes, 2);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
}

TEST(testBipartiteRules) {
    Box<Level> l = make(vt_ctx, "4.2");
    l->pressButton("Not bipartite");                      // round 1 is bipartite
    CHECK_EQ(l->score.mistakes, 1);
    l->pressButton("Submit");                             // nothing coloured yet
    CHECK_EQ(l->score.mistakes, 2);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
}

TEST(testBridgesSubmitAndAssist) {
    Box<Level> l = make(vt_ctx, "5.1");
    l->clickEdge(0);                                        // A-B is on a triangle: not a bridge
    l->pressButton("Submit");
    CHECK_EQ(l->score.mistakes, 1);
    l->pressButton("Clear");
    l->pressButton("Reveal DFS numbers");
    CHECK_EQ(l->score.assisted, true);
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK_EQ(l->stars(), 1);
    Box<Level> m = make(vt_ctx, "5.1");
    CHECK(m->reference.find("C-D") != std::string::npos);
    CHECK(m->reference.find("Articulation points: A, C, D, F") != std::string::npos);
}

TEST(testFlowPathRules) {
    Box<Level> l = make(vt_ctx, "5.2");
    l->clickVertex(5);                                    // A has no direct street to F
    CHECK_EQ(l->score.mistakes, 1);
    l->pressButton("No more paths");                      // paths exist
    CHECK_EQ(l->score.mistakes, 2);
    l->clickVertex(1); l->clickVertex(3); l->clickVertex(5);   // A-B-D-F is shortest (3 edges): accepted
    CHECK_EQ(l->score.mistakes, 2);
    CHECK_EQ(l->edgeBadge(0), std::string("12/16"));      // bottleneck 12
    play(*l);
    CHECK_EQ(l->status, LevelStatus::Won);
    CHECK(l->reference.find("23") != std::string::npos);
}

TEST(testFlowRejectsLongerPath) {
    Box<Level> l = make(vt_ctx, "5.2");
    // A-C-E-F has 3 edges too, so build a longer one: A-B-D-C-E-F (5 edges) must be refused
    l->clickVertex(1); l->clickVertex(3); l->clickVertex(2); l->clickVertex(4); l->clickVertex(5);
    CHECK_EQ(l->score.mistakes, 1);
    CHECK_EQ(l->edgeBadge(0), std::string("0/16"));       // nothing was augmented
}

// ------------------------------------------------------------------------------------------------------------- save file
TEST(testSaveManagerRoundTrip) {
    SaveManager s("/tmp/vh_test_save.txt");
    s.reset();
    s.record("1.1", 2);
    s.record("1.1", 1);                                   // a worse result never replaces the best
    s.record("2.1", 3);
    CHECK(s.save());
    SaveManager t("/tmp/vh_test_save.txt");
    CHECK(t.load());
    CHECK_EQ(t.stars("1.1"), 2);
    CHECK_EQ(t.stars("2.1"), 3);
    CHECK_EQ(t.stars("9.9"), 0);
    CHECK_EQ(t.totalStars(), 5);
    std::remove("/tmp/vh_test_save.txt");
}

// ------------------------------------------------------------------------------------------------------------- execution evidence
TEST(testExecutionRecordShowsState) {
    Box<Level> l = make(vt_ctx, "2.1");
    List<std::string> before = l->panel();
    l->step();
    l->step();
    List<std::string> after = l->panel();
    CHECK(before != after);                               // the state panel really changes while the algorithm runs
    CHECK(l->history.size() >= (size_t)3);
    play(*l);
    CHECK(l->history.size() > (size_t)10);
}

}  // namespace

void registerGameTests(vt::Runner& r) {
    r.add("Campaign", "Five acts, ten missions, correct order", "levels/act1..5.json", testCampaignShape);
    r.add("Campaign", "Perfect play clears every mission with 3 stars", "10 levels, autoPlay", testEveryLevelPerfectPlayThreeStars);
    r.add("Campaign", "Run (guided) clears every mission but earns 1 star", "10 levels, run()", testEveryLevelRunIsAnAssist);
    r.add("Campaign", "Restart restores the initial state", "level 2.1 after 2 steps", testRestartRestoresInitialState);
    r.add("Scoring", "Heat capacity formula and star rules", "ScoreState with route / selection budgets", testScoreRules);
    r.add("Scoring", "Dijkstra heat equals route cost, capacity ceil(1.5x)+2", "level 2.1", testDijkstraHeatCapacityAndTravelCost);
    r.add("Scoring", "Mistakes cost heat and stars", "2.1: 1 and 2 wrong clicks", testDijkstraMistakesAndTwoStars);
    r.add("Scoring", "Wrong street in the route phase is a mistake", "2.1 route click on a non-neighbour", testDijkstraWrongRouteStreetIsMistake);
    r.add("Scoring", "Exhausted heat budget loses the level", "3.1 rejecting every edge", testHeatExhaustionLosesLevel);
    r.add("Missions", "1.1 representation questions", "wrong then right answers", testRepresentationLevelAnswers);
    r.add("Missions", "1.2 BFS / DFS follow the real algorithms", "BFS order from the algorithm module", testTraversalLevelFollowsRealBfsDfs);
    r.add("Missions", "2.2 negative weights are never changed", "level 2.2, both rounds", testBellmanFordKeepsNegativeWeights);
    r.add("Missions", "2.2 pass prediction and cycle question", "wrong prediction, wrong cycle answer", testBellmanFordPredictionAndCycleQuestion);
    r.add("Missions", "3.1 Kruskal decisions end at MST weight 39", "wrong Reject then perfect play", testKruskalDecisionsAndMstWeight);
    r.add("Missions", "3.2 Prim rejects non-crossing and non-cheapest edges", "edges E-F and A-C", testPrimRejectsNonCheapestAndNonCrossing);
    r.add("Missions", "4.1 topological sort rules", "C before its prerequisites; Impossible on a DAG", testTopoSortRules);
    r.add("Missions", "4.2 bipartite rules", "Not bipartite on a bipartite graph; empty submit", testBipartiteRules);
    r.add("Missions", "5.1 bridges submit and assist cap", "wrong selection, reveal, correct", testBridgesSubmitAndAssist);
    r.add("Missions", "5.2 flow path rules (shortest augmenting path)", "A-B-D-F, then a 5-edge path", testFlowPathRules);
    r.add("Missions", "5.2 a longer augmenting path is refused", "A-B-D-C-E-F", testFlowRejectsLongerPath);
    r.add("Save", "Progress file round trip", "3 records, reload", testSaveManagerRoundTrip);
    r.add("Evidence", "State panel and history change during a run", "2.1 steps", testExecutionRecordShowsState);
}
