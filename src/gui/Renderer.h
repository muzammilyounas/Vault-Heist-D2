#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>
#include "../game/Level.h"
#include "AnimationController.h"
#include "LayoutEngine.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// Renderer - draws rooms, corridors, badges, highlights, ghost slots and the
// heap array view. It only reads Frames (from the AnimationController) and
// NodeDecor callbacks (from the level / sandbox).
// ---------------------------------------------------------------------------
struct Scene {
    const Frame* prev = nullptr;      // interpolate from ...
    const Frame* cur = nullptr;       // ... to this frame
    double t = 1.0;                   // eased progress
    std::function<NodeDecor(int)> decor;
    int hoverId = -1;
    int selectedId = -1;
    int dragId = -1;
    sf::Vector2f dragPos;
    std::vector<int> hintIds;
    float pulse = 0.f;                // 0..1 animation clock for pulses
    std::vector<GhostSlot> ghosts;
    bool showHeightBadge = false;     // default badge when decor gives none
};

struct GhostHit {
    GhostSlot slot;
    sf::Vector2f pos;
};

class Renderer {
public:
    Renderer(const Fonts& f, const LayoutEngine& l) : fonts_(f), layout_(l) {}

    // Tree in WORLD coordinates. Returns interpolated node positions (for hit tests).
    std::vector<NodePos> drawTree(sf::RenderTarget& t, const Scene& s);
    std::vector<GhostHit> ghostPositions(const Scene& s, const std::vector<NodePos>& pos) const;
    void drawGhosts(sf::RenderTarget& t, const std::vector<GhostHit>& g, sf::Vector2f mouseWorld);

    // Heap array in SCREEN coordinates inside area. Returns cell rectangles.
    std::vector<sf::FloatRect> drawHeapArray(sf::RenderTarget& t, const Scene& s, sf::FloatRect area);

    // Hover tooltip (screen coords) with key, height, balance factor, size, depth.
    void drawTooltip(sf::RenderTarget& t, const TreeSnap& snap, int id, sf::Vector2f screen, bool heap);
    void drawLegend(sf::RenderTarget& t, sf::Vector2f at);

    void drawRoom(sf::RenderTarget& t, sf::Vector2f p, int value, const NodeDecor& d, bool hover, bool selected,
                  sf::Color ring, float ringWidth, float scale = 1.f);

private:
    const Fonts& fonts_;
    const LayoutEngine& layout_;
    void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color c);
};

// helpers for event-driven highlighting
bool eventTouches(const Event& e, int id);
sf::Color eventColor(const Event& e);
