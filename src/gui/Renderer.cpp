#include "../core/Algo.h"
#include "../core/Box.h"
#include "Renderer.h"
#include <cmath>
#include "Theme.h"

static sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) { return a + (b - a) * t; }

bool eventTouches(const Event& e, int id) {
    switch (e.type) {
        case EventType::VISIT: case EventType::COMPARE: case EventType::INSERT: case EventType::UNLINK:
        case EventType::SWAP_CHILDREN: case EventType::UPDATE_HEIGHT: case EventType::UPDATE_SIZE:
        case EventType::BALANCE_ALERT: case EventType::HIGHLIGHT_SUBTREE: case EventType::MARK_SORTED:
            return e.a == id;
        case EventType::SWAP_VALUE: case EventType::ROTATE: case EventType::HEAP_SWAP:
            return e.a == id || e.b == id;
        case EventType::EXTRACT_MAX: return id == 0;
        default: return false;
    }
}

sf::Color eventColor(const Event& e) {
    switch (e.type) {
        case EventType::BALANCE_ALERT: return Theme::Violation();
        case EventType::INSERT: return Theme::Balanced();
        case EventType::UNLINK: return Theme::Violation();
        case EventType::ROTATE: case EventType::SWAP_VALUE: case EventType::HEAP_SWAP:
        case EventType::EXTRACT_MAX: return Theme::Gold();
        case EventType::HIGHLIGHT_SUBTREE:
            return e.text == "skipped" ? Theme::Skipped() : e.text == "successor" ? sf::Color(170, 110, 220) : Theme::Gold();
        case EventType::MARK_SORTED: return Theme::Balanced();
        default: return Theme::Visit();
    }
}

void Renderer::line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color c) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.5f) return;
    sf::RectangleShape r(sf::Vector2f(len, w));
    r.setOrigin(0, w / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
    r.setFillColor(c);
    t.draw(r);
}

void Renderer::drawRoom(sf::RenderTarget& t, sf::Vector2f p, int value, const NodeDecor& d, bool hover, bool selected,
                        sf::Color ring, float ringWidth, float scale) {
    float r = layout_.radius * scale;
    sf::CircleShape c(r, 40);
    c.setOrigin(r, r);
    c.setPosition(p);
    c.setFillColor(Theme::markColor(d.mark));
    c.setOutlineThickness(ringWidth > 0 ? ringWidth : (hover ? 3.f : 2.f));
    c.setOutlineColor(ringWidth > 0 ? ring : (selected ? sf::Color(200, 150, 255) : hover ? Theme::Gold() : Theme::Edge()));
    t.draw(c);
    if (d.mark == Mark::Target || d.mark == Mark::Result) {      // double ring for gold rooms
        sf::CircleShape c2(r + 5.f, 40);
        c2.setOrigin(r + 5.f, r + 5.f);
        c2.setPosition(p);
        c2.setFillColor(sf::Color::Transparent);
        c2.setOutlineThickness(1.5f);
        c2.setOutlineColor(Theme::Gold());
        t.draw(c2);
    }
    if (d.mark == Mark::Violation) {                             // warning triangle outline
        sf::CircleShape tri(r + 9.f, 3);
        tri.setOrigin(r + 9.f, r + 9.f);
        tri.setPosition(p);
        tri.setFillColor(sf::Color::Transparent);
        tri.setOutlineThickness(1.5f);
        tri.setOutlineColor(Theme::Violation());
        t.draw(tri);
    }
    std::string label = d.hideValue ? "?" : std::to_string(value);
    unsigned size = label.size() > 3 ? 13 : 17;
    drawText(t, fonts_.bold, label, p.x, p.y - size * 0.62f, size, Theme::Text(), true);
    std::string g = Theme::markGlyph(d.mark);
    if (!g.empty() && d.mark != Mark::Hidden)
        drawText(t, fonts_.bold, g, p.x + r * 0.85f, p.y - r * 1.25f, 14, Theme::markColor(d.mark), true);
    if (!d.badge.empty()) {
        float w = textWidth(fonts_.regular, d.badge, 12) + 10.f;
        sf::RectangleShape b(sf::Vector2f(w, 17.f));
        b.setOrigin(w / 2.f, 0);
        b.setPosition(p.x, p.y + r + 3.f);
        sf::Color bc = d.badgeMark == Mark::None ? sf::Color(60, 60, 75) : Theme::markColor(d.badgeMark);
        b.setFillColor(sf::Color(bc.r / 2, bc.g / 2, bc.b / 2, 230));
        b.setOutlineThickness(1.f);
        b.setOutlineColor(bc);
        t.draw(b);
        drawText(t, fonts_.regular, d.badge, p.x, p.y + r + 3.f, 12, Theme::Text(), true);
    }
}

List<NodePos> Renderer::drawTree(sf::RenderTarget& t, const Scene& s) {
    List<NodePos> out;
    if (!s.cur) return out;
    const TreeSnap& snap = s.cur->snap;
    List<NodePos> now = layout_.layoutTree(snap);
    List<NodePos> before = s.prev ? layout_.layoutTree(s.prev->snap) : now;
    float e = (float)s.t;

    // heap swap: the two values travel between their cells
    int swapA = -1, swapB = -1;
    if (s.cur->hasEvent && s.cur->ev.type == EventType::HEAP_SWAP && e < 1.f) { swapA = s.cur->ev.a; swapB = s.cur->ev.b; }

    for (auto& np : now) {
        sf::Vector2f from = np.pos, p;
        if (s.cur->heap) {
            if (np.id == swapA) LayoutEngine::find(now, swapB, from);
            else if (np.id == swapB) LayoutEngine::find(now, swapA, from);
        } else {
            LayoutEngine::find(before, np.id, from);
        }
        p = lerp(from, np.pos, e);
        if (np.id == s.dragId) p = s.dragPos;
        out.push_back({np.id, p});
    }
    auto posOf = [&](int idx, sf::Vector2f& p) { return LayoutEngine::find(out, snap.nodes[idx].id, p); };

    // subtree tint for HIGHLIGHT_SUBTREE (skipped = grey whole subtree)
    List<char> tinted;
    tinted.assign(snap.nodes.size(), 0);
    if (s.cur->hasEvent && s.cur->ev.type == EventType::HIGHLIGHT_SUBTREE && s.cur->ev.text == "skipped") {
        int r = snap.indexOf(s.cur->ev.a);
        List<int> st;
        if (r >= 0) st.push_back(r);
        while (!st.empty()) {
            int i = st.back();
            st.pop_back();
            tinted[i] = 1;
            if (snap.nodes[i].left >= 0) st.push_back(snap.nodes[i].left);
            if (snap.nodes[i].right >= 0) st.push_back(snap.nodes[i].right);
        }
    }

    // corridors
    for (size_t i = 0; i < snap.nodes.size(); ++i) {
        int par = snap.nodes[i].parent;
        if (par < 0) continue;
        sf::Vector2f a, b;
        if (posOf(par, a) && posOf((int)i, b)) line(t, a, b, 3.f, tinted[i] ? sf::Color(70, 70, 75) : Theme::Edge());
    }

    // rooms
    for (size_t i = 0; i < snap.nodes.size(); ++i) {
        const SnapNode& n = snap.nodes[i];
        sf::Vector2f p;
        posOf((int)i, p);
        NodeDecor d = s.decor ? s.decor->decorate(n.id) : NodeDecor();
        if (d.badge.empty() && s.showHeightBadge && !s.cur->heap) d.badge = "h=" + std::to_string(n.height);
        if (tinted[i]) { d.mark = Mark::Skipped; d.hideValue = false; }
        sf::Color ring = Theme::Edge();
        float ringW = 0;
        float scale = 1.f;
        if (s.cur->hasEvent && eventTouches(s.cur->ev, n.id)) {
            ring = eventColor(s.cur->ev);
            ringW = 5.f;
            if (s.cur->ev.type == EventType::INSERT && s.prev && s.prev->snap.indexOf(n.id) < 0) scale = 0.3f + 0.7f * e;
            if (s.cur->ev.type == EventType::VISIT || s.cur->ev.type == EventType::COMPARE)
                scale = 1.f + 0.12f * std::sin(e * 3.14159f);
        }
        for (int h : s.hintIds)
            if (h == n.id) { ring = Theme::Gold(); ringW = 3.f + 3.f * s.pulse; }
        drawRoom(t, p, n.value, d, n.id == s.hoverId, n.id == s.selectedId, ring, ringW, scale);
        // compare arrow label
        if (s.cur->hasEvent && s.cur->ev.type == EventType::COMPARE && s.cur->ev.text != "heap" && s.cur->ev.a == n.id) {
            const Event& ev = s.cur->ev;
            std::string cmp = std::to_string(ev.c) + (ev.d < 0 ? " < " : ev.d > 0 ? " > " : " = ") + std::to_string(n.value);
            std::string arrow = ev.d < 0 ? "\xE2\x86\x99 left" : ev.d > 0 ? "right \xE2\x86\x98" : "found!";
            drawText(t, fonts_.bold, cmp, p.x, p.y - 58.f, 15, Theme::Visit(), true);
            drawText(t, fonts_.regular, arrow, p.x, p.y - 40.f, 13, Theme::Visit(), true);
        }
    }
    // rooms that disappeared in this frame (UNLINK) shrink away at their old position
    if (s.prev && !s.cur->heap && e < 1.f) {
        for (auto& op : before) {
            if (snap.indexOf(op.id) >= 0) continue;
            int pi = s.prev->snap.indexOf(op.id);
            if (pi < 0) continue;
            NodeDecor gone;
            gone.mark = Mark::Skipped;
            drawRoom(t, op.pos, s.prev->snap.nodes[pi].value, gone, false, false, Theme::Violation(), 2.f, 1.f - e);
        }
    }
    // rotation label
    if (s.cur->hasEvent && s.cur->ev.type == EventType::ROTATE) {
        sf::Vector2f p;
        if (LayoutEngine::find(out, s.cur->ev.b, p))
            drawText(t, fonts_.bold, s.cur->ev.text + " rotation", p.x, p.y - 62.f, 18, Theme::Gold(), true);
    }
    return out;
}

List<GhostHit> Renderer::ghostPositions(const Scene& s, const List<NodePos>& pos) const {
    List<GhostHit> g;
    for (auto& gs : s.ghosts) {
        sf::Vector2f p;
        if (!LayoutEngine::find(pos, gs.parentId, p)) continue;
        g.push_back({gs, {p.x + (gs.side == 0 ? -layout_.spacing * 0.5f : layout_.spacing * 0.5f), p.y + layout_.levelGap * 0.8f}});
    }
    return g;
}

void Renderer::drawGhosts(sf::RenderTarget& t, const List<GhostHit>& g, sf::Vector2f mouse) {
    for (auto& h : g) {
        // dashed ring: 12 short arcs
        float r = layout_.radius;
        bool hot = std::hypot(mouse.x - h.pos.x, mouse.y - h.pos.y) < r;
        for (int k = 0; k < 12; ++k) {
            float a0 = k * 3.14159f / 6.f, a1 = a0 + 0.3f;
            line(t, {h.pos.x + r * std::cos(a0), h.pos.y + r * std::sin(a0)},
                 {h.pos.x + r * std::cos(a1), h.pos.y + r * std::sin(a1)}, 2.5f, hot ? Theme::Gold() : Theme::Dim());
        }
        drawText(t, fonts_.regular, "+", h.pos.x, h.pos.y - 11.f, 18, hot ? Theme::Gold() : Theme::Dim(), true);
    }
}

List<sf::FloatRect> Renderer::drawHeapArray(sf::RenderTarget& t, const Scene& s, sf::FloatRect area) {
    List<sf::FloatRect> cells;
    if (!s.cur) return cells;
    const auto& arr = s.cur->arr;
    int n = (int)arr.size(), hs = s.cur->heapSize;
    if (n == 0) { drawText(t, fonts_.regular, "(empty array)", area.left + 10, area.top + 30, 15, Theme::Dim()); return cells; }
    float gap = 6.f;
    float cell = (area.width - 20.f - gap * (n - 1)) / n;
    if (cell > 58.f) cell = 58.f;
    if (cell < 18.f) cell = 18.f;
    float x0 = area.left + 10.f, y0 = area.top + 30.f;
    float e = (float)s.t;
    int swapA = -1, swapB = -1;
    if (s.cur->hasEvent && s.cur->ev.type == EventType::HEAP_SWAP && e < 1.f) { swapA = s.cur->ev.a; swapB = s.cur->ev.b; }

    // region labels (text, not only colour)
    drawText(t, fonts_.bold, "ACTIVE HEAP (size " + std::to_string(hs) + ")", x0, area.top + 4.f, 14, Theme::Gold());
    if (hs < n) {
        float sx = x0 + hs * (cell + gap);
        drawText(t, fonts_.bold, "SORTED REGION", sx, area.top + 4.f, 14, Theme::Balanced());
        line(t, {sx - gap / 2.f, y0 - 6.f}, {sx - gap / 2.f, y0 + cell + 22.f}, 3.f, Theme::Balanced());
    }
    for (int i = 0; i < n; ++i) {
        sf::FloatRect r(x0 + i * (cell + gap), y0, cell, cell);
        cells.push_back(r);
        float drawX = r.left;
        if (i == swapA) drawX = lerp({x0 + swapB * (cell + gap), 0}, {r.left, 0}, e).x;
        if (i == swapB) drawX = lerp({x0 + swapA * (cell + gap), 0}, {r.left, 0}, e).x;
        NodeDecor d = s.decor ? s.decor->decorate(i) : NodeDecor();
        bool sorted = i >= hs;
        sf::Color fill = sorted ? sf::Color(40, 90, 60) : Theme::markColor(d.mark == Mark::None ? Mark::None : d.mark);
        sf::Color edge = sorted ? Theme::Balanced() : Theme::Edge();
        float ew = 1.5f;
        if (s.cur->hasEvent && eventTouches(s.cur->ev, i)) { edge = eventColor(s.cur->ev); ew = 4.f; }
        // HEAP_BUILD / HEAPIFY_START: highlight the whole active heap region (spec 4.3)
        if (s.cur->hasEvent && !sorted &&
            (s.cur->ev.type == EventType::HEAP_BUILD || s.cur->ev.type == EventType::HEAPIFY_START)) {
            edge = Theme::Gold();
            ew = maxOf(ew, 2.5f);
        }
        if (i == s.selectedId) { edge = sf::Color(200, 150, 255); ew = 4.f; }
        for (int h : s.hintIds) if (h == i) { edge = Theme::Gold(); ew = 3.f + 3.f * s.pulse; }
        if (i == s.hoverId) ew += 1.f;
        sf::RectangleShape rs(sf::Vector2f(cell, cell));
        rs.setPosition(drawX, r.top);
        rs.setFillColor(fill);
        rs.setOutlineThickness(ew);
        rs.setOutlineColor(edge);
        t.draw(rs);
        unsigned size = cell > 36 ? 17 : 12;
        drawText(t, fonts_.bold, std::to_string(arr[i]), drawX + cell / 2.f, r.top + cell / 2.f - size * 0.65f, size, Theme::Text(), true);
        drawText(t, fonts_.regular, "[" + std::to_string(i) + "]", r.left + cell / 2.f, r.top + cell + 3.f, 11, Theme::Dim(), true);
        if (sorted) drawText(t, fonts_.regular, "\xE2\x9C\x93", r.left + cell - 8.f, r.top - 1.f, 11, Theme::Balanced(), true);
    }
    return cells;
}

void Renderer::drawTooltip(sf::RenderTarget& t, const TreeSnap& snap, int id, sf::Vector2f p, bool heap) {
    int i = snap.indexOf(id);
    if (i < 0) return;
    const SnapNode& n = snap.nodes[i];
    List<std::string> lines;
    lines.push_back((heap ? "value " : "key ") + std::to_string(n.value) + (heap ? "   index " + std::to_string(n.id) : ""));
    lines.push_back("height " + std::to_string(n.height) + "   depth " + std::to_string(n.depth));
    int bf = snap.balanceFactor(i);
    lines.push_back("balance " + std::string(bf > 0 ? "+" : "") + std::to_string(bf) + "   size " + std::to_string(n.size));
    if (heap) lines.push_back("parent [" + std::to_string((n.id - 1) / 2) + "]  children [" + std::to_string(2 * n.id + 1) + "],[" + std::to_string(2 * n.id + 2) + "]");
    float w = 0;
    for (auto& l : lines) w = maxOf(w, textWidth(fonts_.regular, l, 13));
    sf::FloatRect r(p.x + 16.f, p.y + 10.f, w + 16.f, lines.size() * 18.f + 10.f);
    drawPanel(t, r, sf::Color(20, 22, 32, 240), Theme::Gold());
    float y = r.top + 5.f;
    for (auto& l : lines) { drawText(t, fonts_.regular, l, r.left + 8.f, y, 13, Theme::Text()); y += 18.f; }
}

void Renderer::drawLegend(sf::RenderTarget& t, sf::Vector2f at) {
    int marks[] = {Mark::Current, Mark::Visited, Mark::Target, Mark::Skipped, Mark::Balanced, Mark::Warning, Mark::Violation};
    float x = at.x;
    for (int m : marks) {
        sf::CircleShape c(7.f);
        c.setFillColor(Theme::markColor(m));
        c.setPosition(x, at.y + 2.f);
        t.draw(c);
        std::string s = Theme::markGlyph(m) + " " + Theme::markWord(m);
        float w = drawText(t, fonts_.regular, s, x + 18.f, at.y, 12, Theme::Dim());
        x += w + 34.f;
    }
}
