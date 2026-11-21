#include "../core/Algo.h"
#include "../core/Box.h"
#include "Renderer.h"
#include <cmath>
#include "Theme.h"
#include "Cartoon.h"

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
    // Each room is a cartoon safe: hard shadow, rounded steel box with a thick
    // ink outline, two hinges on the left and a round handle on the right.
    float r = layout_.radius * scale;
    if (r < 0.5f) return;
    sf::Color ink = Theme::Ink();
    sf::Color body = Theme::markColor(d.mark);
    float side = 2.f * r, rad = r * 0.32f;
    sf::FloatRect box(p.x - r, p.y - r, side, side);
    // treasure glow behind gold safes
    if (d.mark == Mark::Target || d.mark == Mark::Result) {
        sf::CircleShape g(r * 1.55f, 32);
        g.setOrigin(r * 1.55f, r * 1.55f);
        g.setPosition(p);
        g.setFillColor(withAlpha(Theme::Gold(), 0.18f));
        t.draw(g);
    }
    drawRoundRect(t, sf::FloatRect(box.left + 4.f, box.top + 5.f, side, side), rad, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
    // event / hint / hover / selection ring around the safe
    sf::Color ringC = ringWidth > 0 ? ring : selected ? sf::Color(196, 140, 255) : hover ? Theme::Gold() : sf::Color::Transparent;
    float ringW = ringWidth > 0 ? ringWidth : (selected || hover) ? 3.5f : 0.f;
    if (ringW > 0.f) {
        float g = 3.f + ringW / 2.f;
        drawRoundRect(t, sf::FloatRect(box.left - g, box.top - g, side + 2 * g, side + 2 * g), rad + g,
                      sf::Color::Transparent, ringC, ringW);
    }
    drawRoundRect(t, box, rad, body, ink, maxOf(2.f, 3.5f * scale));
    drawRoundRect(t, sf::FloatRect(box.left + 4.f, box.top + 3.5f, side - 8.f, side * 0.16f), rad * 0.5f,
                  sf::Color(255, 255, 255, 60), sf::Color::Transparent);          // shine
    if (r > 14.f) {
        sf::RectangleShape hinge(sf::Vector2f(4.f * scale, 7.f * scale));
        hinge.setFillColor(ink);
        hinge.setPosition(box.left - 2.f * scale, box.top + side * 0.22f);
        t.draw(hinge);
        hinge.setPosition(box.left - 2.f * scale, box.top + side * 0.66f);
        t.draw(hinge);
        sf::CircleShape handle(3.2f * scale, 12);
        handle.setOrigin(3.2f * scale, 3.2f * scale);
        handle.setPosition(box.left + side - 6.5f * scale, p.y);
        handle.setFillColor(darken(body, 0.35f));
        handle.setOutlineThickness(1.5f);
        handle.setOutlineColor(ink);
        t.draw(handle);
    }
    if (d.mark == Mark::Violation) {                             // warning triangle outline
        sf::CircleShape tri(r * 1.45f + 6.f, 3);
        tri.setOrigin(r * 1.45f + 6.f, r * 1.45f + 6.f);
        tri.setPosition(p);
        tri.setFillColor(sf::Color::Transparent);
        tri.setOutlineThickness(2.5f);
        tri.setOutlineColor(Theme::Violation());
        t.draw(tri);
    }
    std::string label = d.hideValue ? "?" : std::to_string(value);
    unsigned size = label.size() > 3 ? 17 : 22;                      // Barlow Condensed is narrow: numbers can be larger and still fit
    drawText(t, fonts_.hud(), label, p.x - 1.f, p.y - size * 0.66f, size, Theme::onMark(d.mark), true);
    // glyph sticker on the top-right corner (non-colour signal)
    std::string g = Theme::markGlyph(d.mark);
    if (!g.empty() && d.mark != Mark::Hidden) {
        sf::Vector2f sp(box.left + side, box.top);
        sf::CircleShape st(9.f, 20);
        st.setOrigin(9.f, 9.f);
        st.setPosition(sp);
        st.setFillColor(Theme::Text());
        st.setOutlineThickness(2.f);
        st.setOutlineColor(ink);
        t.draw(st);
        drawText(t, fonts_.symbols, g, sp.x, sp.y - 9.f, 12, darken(Theme::markColor(d.mark), 0.25f), true);   // check marks, stars, arrows: DejaVu
    }
    if (!d.badge.empty()) {
        float w = textWidth(fonts_.hud(), d.badge, 14) + 12.f;
        sf::Color bc = d.badgeMark == Mark::None ? Theme::Text() : Theme::markColor(d.badgeMark);
        drawRoundRect(t, sf::FloatRect(p.x - w / 2.f, box.top + side + 5.f, w, 18.f), 9.f, bc, ink, 2.f);
        drawText(t, fonts_.hud(), d.badge, p.x, box.top + side + 5.f, 14, ink, true);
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
        if (!posOf(par, a) || !posOf((int)i, b)) continue;
        // a corridor is an air duct: thick ink outline, steel inside, a faint seam
        sf::Color duct = tinted[i] ? sf::Color(84, 86, 104) : sf::Color(160, 170, 192);
        line(t, a, b, 11.f, Theme::Ink());
        line(t, a, b, 5.f, duct);
        line(t, a, b, 1.f, darken(duct, 0.3f));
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
            drawInkText(t, fonts_.hud(), cmp, p.x, p.y - 62.f, 18, Theme::Visit(), 3.f, true);
            drawInkText(t, fonts_.symbols, arrow, p.x, p.y - 42.f, 13, Theme::Text(), 2.5f, true);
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
            drawInkText(t, fonts_.ui(), s.cur->ev.text + " rotation", p.x, p.y - 64.f, 18, Theme::Gold(), 3.f, true);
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
    drawText(t, fonts_.ui(), "ACTIVE HEAP (size " + std::to_string(hs) + ")", x0, area.top + 4.f, 14, Theme::Gold());
    if (hs < n) {
        float sx = x0 + hs * (cell + gap);
        drawText(t, fonts_.ui(), "SORTED REGION", sx, area.top + 4.f, 14, Theme::Balanced());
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
        sf::Color fill = sorted ? Theme::Balanced() : Theme::markColor(d.mark == Mark::None ? Mark::None : d.mark);
        sf::Color edge = Theme::Ink();
        float ew = 2.5f;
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
        drawRoundRect(t, sf::FloatRect(drawX + 2.f, r.top + 4.f, cell, cell), 6.f, sf::Color(0, 0, 0, 100),
                      sf::Color::Transparent);                          // shadow
        drawRoundRect(t, sf::FloatRect(drawX, r.top, cell, cell), 6.f, fill, edge, ew);
        drawRoundRect(t, sf::FloatRect(drawX + 3.f, r.top + 3.f, cell - 6.f, cell * 0.4f), 4.f,
                      sf::Color(255, 255, 255, 16), sf::Color::Transparent);   // bevel sheen
        unsigned size = cell > 36 ? 17 : 12;
        drawText(t, fonts_.hud(), std::to_string(arr[i]), drawX + cell / 2.f, r.top + cell / 2.f - size * 0.65f, size,
                 sorted ? Theme::Ink() : Theme::onMark(d.mark), true);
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
        c.setOutlineThickness(2.f);
        c.setOutlineColor(Theme::Ink());
        c.setPosition(x, at.y + 2.f);
        t.draw(c);
        std::string s = Theme::markGlyph(m) + " " + Theme::markWord(m);
        float w = drawText(t, fonts_.regular, s, x + 18.f, at.y, 12, Theme::Dim());
        x += w + 34.f;
    }
}
