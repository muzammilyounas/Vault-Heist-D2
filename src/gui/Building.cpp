#include "Building.h"
#include <cmath>
#include "../core/Algo.h"
#include "Dungeon.h"
#include "Patrol.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

sf::Color C(int r, int g, int b, int a = 255) { return sf::Color((sf::Uint8)r, (sf::Uint8)g, (sf::Uint8)b, (sf::Uint8)a); }
float pi() { return 3.14159265f; }

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(fill);
    r.setOutlineThickness(edge.a ? th : 0.f);
    r.setOutlineColor(edge);
    t.draw(r);
}
void disc(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f, float sx = 1.f) {
    sf::CircleShape s(r, 36);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setScale(sx, 1.f);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}
void poly(sf::RenderTarget& t, const sf::Vector2f* p, int n, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::ConvexShape s((std::size_t)n);
    for (int i = 0; i < n; ++i) s.setPoint((std::size_t)i, p[i]);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}
void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color col) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;
    sf::RectangleShape s(sf::Vector2f(len, w));
    s.setOrigin(0.f, w / 2.f);
    s.setPosition(a);
    s.setRotation(std::atan2(dy, dx) * 180.f / pi());
    s.setFillColor(col);
    t.draw(s);
}
// soft light cone fading out (vertex alpha), used for lamps, cameras and searchlights
void cone(sf::RenderTarget& t, sf::Vector2f apex, sf::Vector2f a, sf::Vector2f b, sf::Color col) {
    sf::Vertex v[3] = {sf::Vertex(apex, col), sf::Vertex(a, sf::Color(col.r, col.g, col.b, 0)), sf::Vertex(b, sf::Color(col.r, col.g, col.b, 0))};
    t.draw(v, 3, sf::Triangles);
}
float h01(unsigned seed, int a, int b) { return hash01((int)((seed * 2654435761u + (unsigned)a * 40503u + (unsigned)b * 9973u) & 0x7fffffffu)); }

// ---- furniture and props (x = centre, fy = floor line; s = scale: 1 is a 130 px tall floor) ------------------------------------------
struct Prop {
    static constexpr int Door = 0, Stairs = 1, Lift = 2, Books = 3, Plant = 4, Cooler = 5, Desk = 6, Couch = 7, Painting = 8, Lamp = 9, Window = 10,
                         Capsule = 11, LabTable = 12, Hazard = 13, FuseBox = 14, Chest = 15, Banner = 16;
};

void drawProp(sf::RenderTarget& t, int kind, float x, float fy, float s, float top, unsigned seed) {
    const sf::Color ink = Theme::Ink();
    const float ol = 2.f * s;
    switch (kind) {
        case Prop::Door: {
            rect(t, x - 22.f * s, fy - 84.f * s, 44.f * s, 84.f * s, C(122, 84, 52), ink, ol);
            rect(t, x - 16.f * s, fy - 76.f * s, 32.f * s, 30.f * s, C(146, 104, 66), ink, ol * 0.6f);
            rect(t, x - 16.f * s, fy - 40.f * s, 32.f * s, 32.f * s, C(146, 104, 66), ink, ol * 0.6f);
            disc(t, sf::Vector2f(x + 14.f * s, fy - 42.f * s), 3.f * s, C(250, 200, 60), ink, ol * 0.5f);
            break;
        }
        case Prop::Stairs: {                                                       // dark stairwell with stepped stairs
            rect(t, x - 30.f * s, fy - 86.f * s, 60.f * s, 86.f * s, C(26, 22, 28), ink, ol);
            sf::Vector2f p[14];
            int n = 0;
            p[n++] = sf::Vector2f(x - 28.f * s, fy);
            for (int k = 0; k < 6; ++k) {
                p[n++] = sf::Vector2f(x - 28.f * s + 9.f * s * (float)k, fy - 12.f * s * (float)(k + 1));
                p[n++] = sf::Vector2f(x - 28.f * s + 9.f * s * (float)(k + 1), fy - 12.f * s * (float)(k + 1));
            }
            p[n++] = sf::Vector2f(x + 26.f * s, fy);
            poly(t, p, n, C(112, 88, 66), ink, ol * 0.7f);
            break;
        }
        case Prop::Lift: {
            rect(t, x - 30.f * s, fy - 86.f * s, 60.f * s, 86.f * s, C(168, 174, 188), ink, ol);
            rect(t, x - 26.f * s, fy - 80.f * s, 24.f * s, 76.f * s, C(196, 202, 214), ink, ol * 0.6f);
            rect(t, x + 2.f * s, fy - 80.f * s, 24.f * s, 76.f * s, C(196, 202, 214), ink, ol * 0.6f);
            disc(t, sf::Vector2f(x, fy - 92.f * s), 3.f * s, C(90, 230, 120), ink, ol * 0.5f);
            break;
        }
        case Prop::Books: {
            rect(t, x - 26.f * s, fy - 82.f * s, 52.f * s, 82.f * s, C(138, 92, 56), ink, ol);
            for (int row = 0; row < 3; ++row) {
                float by = fy - 78.f * s + 26.f * s * (float)row;
                rect(t, x - 24.f * s, by + 22.f * s, 48.f * s, 3.f * s, C(96, 62, 36));
                for (int k = 0; k < 7; ++k) {
                    int c = (int)(h01(seed, row, k) * 5.f);
                    sf::Color col = c == 0 ? C(190, 60, 60) : c == 1 ? C(60, 110, 190) : c == 2 ? C(220, 190, 70) : c == 3 ? C(70, 150, 90) : C(150, 90, 170);
                    rect(t, x - 23.f * s + 6.6f * s * (float)k, by + (4.f + 3.f * h01(seed, row, k + 9)) * s, 5.f * s, (18.f - 3.f * h01(seed, row, k + 9)) * s, col, ink, ol * 0.4f);
                }
            }
            break;
        }
        case Prop::Plant: {
            sf::Vector2f pot[4] = {sf::Vector2f(x - 11.f * s, fy - 20.f * s), sf::Vector2f(x + 11.f * s, fy - 20.f * s), sf::Vector2f(x + 8.f * s, fy), sf::Vector2f(x - 8.f * s, fy)};
            poly(t, pot, 4, C(190, 92, 60), ink, ol);
            for (int k = -1; k <= 1; ++k) disc(t, sf::Vector2f(x + (float)k * 10.f * s, fy - (36.f + (k == 0 ? 12.f : 0.f)) * s), 13.f * s, C(70, 170, 80), ink, ol * 0.8f);
            break;
        }
        case Prop::Cooler: {
            rect(t, x - 12.f * s, fy - 46.f * s, 24.f * s, 46.f * s, C(210, 218, 228), ink, ol);
            disc(t, sf::Vector2f(x, fy - 58.f * s), 11.f * s, C(120, 190, 240, 220), ink, ol * 0.8f);
            rect(t, x - 4.f * s, fy - 32.f * s, 8.f * s, 5.f * s, C(70, 120, 190), ink, ol * 0.5f);
            break;
        }
        case Prop::Desk: {
            rect(t, x - 36.f * s, fy - 30.f * s, 72.f * s, 9.f * s, C(150, 104, 62), ink, ol);
            rect(t, x - 32.f * s, fy - 21.f * s, 8.f * s, 21.f * s, C(120, 80, 48), ink, ol * 0.7f);
            rect(t, x + 24.f * s, fy - 21.f * s, 8.f * s, 21.f * s, C(120, 80, 48), ink, ol * 0.7f);
            rect(t, x - 14.f * s, fy - 52.f * s, 28.f * s, 20.f * s, C(50, 60, 74), ink, ol);
            rect(t, x - 11.f * s, fy - 49.f * s, 22.f * s, 14.f * s, C(110, 210, 230), sf::Color::Transparent, 0.f);
            break;
        }
        case Prop::Couch: {
            rect(t, x - 34.f * s, fy - 34.f * s, 68.f * s, 34.f * s, C(70, 100, 170), ink, ol);
            rect(t, x - 34.f * s, fy - 22.f * s, 68.f * s, 12.f * s, C(92, 126, 196), ink, ol * 0.7f);
            rect(t, x - 40.f * s, fy - 30.f * s, 10.f * s, 30.f * s, C(70, 100, 170), ink, ol);
            rect(t, x + 30.f * s, fy - 30.f * s, 10.f * s, 30.f * s, C(70, 100, 170), ink, ol);
            break;
        }
        case Prop::Painting: {
            float py = top + (fy - top) * 0.32f;
            rect(t, x - 26.f * s, py - 18.f * s, 52.f * s, 36.f * s, C(214, 170, 60), ink, ol);
            rect(t, x - 22.f * s, py - 14.f * s, 44.f * s, 28.f * s, C(86, 140, 170), ink, ol * 0.5f);
            sf::Vector2f hill[3] = {sf::Vector2f(x - 22.f * s, py + 14.f * s), sf::Vector2f(x - 4.f * s, py - 4.f * s), sf::Vector2f(x + 22.f * s, py + 14.f * s)};
            poly(t, hill, 3, C(70, 140, 80));
            break;
        }
        case Prop::Lamp: {
            float ly = top + 22.f * s;
            line(t, sf::Vector2f(x, top), sf::Vector2f(x, ly), 2.f * s, ink);
            sf::Vector2f sh[4] = {sf::Vector2f(x - 14.f * s, ly + 12.f * s), sf::Vector2f(x - 7.f * s, ly), sf::Vector2f(x + 7.f * s, ly), sf::Vector2f(x + 14.f * s, ly + 12.f * s)};
            poly(t, sh, 4, C(240, 200, 90), ink, ol * 0.8f);
            cone(t, sf::Vector2f(x, ly + 12.f * s), sf::Vector2f(x - 46.f * s, fy), sf::Vector2f(x + 46.f * s, fy), C(255, 236, 150, 36));
            break;
        }
        case Prop::Window: {
            rect(t, x - 28.f * s, fy - 94.f * s, 56.f * s, 64.f * s, C(24, 30, 70), ink, ol * 1.4f);
            for (int k = 0; k < 6; ++k) disc(t, sf::Vector2f(x - 20.f * s + 8.f * s * (float)(k % 4) + 3.f * (float)k * 0.f, fy - 88.f * s + 9.f * s * (float)(k / 3) * 2.f), 1.2f * s, C(255, 255, 220));
            disc(t, sf::Vector2f(x + 8.f * s, fy - 72.f * s), 10.f * s, C(255, 244, 190));
            disc(t, sf::Vector2f(x + 12.f * s, fy - 75.f * s), 9.f * s, C(24, 30, 70));       // crescent moon
            line(t, sf::Vector2f(x, fy - 94.f * s), sf::Vector2f(x, fy - 30.f * s), 2.f * s, C(110, 74, 44));
            line(t, sf::Vector2f(x - 28.f * s, fy - 62.f * s), sf::Vector2f(x + 28.f * s, fy - 62.f * s), 2.f * s, C(110, 74, 44));
            break;
        }
        case Prop::Capsule: {                                                      // green specimen tube
            rect(t, x - 24.f * s, fy - 82.f * s, 48.f * s, 82.f * s, C(60, 220, 130, 150), ink, ol);
            rect(t, x - 28.f * s, fy - 88.f * s, 56.f * s, 10.f * s, C(110, 116, 130), ink, ol);
            rect(t, x - 28.f * s, fy - 10.f * s, 56.f * s, 10.f * s, C(110, 116, 130), ink, ol);
            disc(t, sf::Vector2f(x, fy - 94.f * s), 4.f * s, C(250, 70, 60), ink, ol * 0.6f);
            for (int k = 0; k < 4; ++k) disc(t, sf::Vector2f(x - 10.f * s + 7.f * s * (float)k, fy - 20.f * s - 14.f * s * (float)k), 2.4f * s, C(190, 255, 210, 200));
            break;
        }
        case Prop::LabTable: {
            rect(t, x - 38.f * s, fy - 32.f * s, 76.f * s, 8.f * s, C(150, 158, 170), ink, ol);
            rect(t, x - 34.f * s, fy - 24.f * s, 6.f * s, 24.f * s, C(100, 108, 120), ink, ol * 0.7f);
            rect(t, x + 28.f * s, fy - 24.f * s, 6.f * s, 24.f * s, C(100, 108, 120), ink, ol * 0.7f);
            disc(t, sf::Vector2f(x - 18.f * s, fy - 44.f * s), 9.f * s, C(110, 240, 150), ink, ol * 0.7f);
            rect(t, x - 21.f * s, fy - 62.f * s, 6.f * s, 10.f * s, C(210, 230, 240), ink, ol * 0.5f);
            rect(t, x + 4.f * s, fy - 52.f * s, 26.f * s, 20.f * s, C(40, 52, 70), ink, ol);
            rect(t, x + 7.f * s, fy - 49.f * s, 20.f * s, 14.f * s, C(100, 230, 160));
            break;
        }
        case Prop::Hazard: {
            sf::Vector2f tri[3] = {sf::Vector2f(x, fy - 70.f * s), sf::Vector2f(x + 20.f * s, fy - 36.f * s), sf::Vector2f(x - 20.f * s, fy - 36.f * s)};
            poly(t, tri, 3, C(252, 206, 52), ink, ol);
            rect(t, x - 1.8f * s, fy - 60.f * s, 3.6f * s, 12.f * s, ink);
            disc(t, sf::Vector2f(x, fy - 43.f * s), 2.2f * s, ink);
            break;
        }
        case Prop::FuseBox: {
            rect(t, x - 16.f * s, fy - 70.f * s, 32.f * s, 40.f * s, C(120, 128, 142), ink, ol);
            disc(t, sf::Vector2f(x, fy - 50.f * s), 6.f * s, C(240, 60, 50), ink, ol * 0.7f);
            rect(t, x - 10.f * s, fy - 38.f * s, 20.f * s, 4.f * s, C(40, 46, 56));
            break;
        }
        case Prop::Chest: {
            rect(t, x - 30.f * s, fy - 34.f * s, 60.f * s, 34.f * s, C(132, 86, 48), ink, ol);
            rect(t, x - 30.f * s, fy - 44.f * s, 60.f * s, 14.f * s, C(160, 106, 58), ink, ol);
            rect(t, x - 5.f * s, fy - 36.f * s, 10.f * s, 12.f * s, C(250, 200, 60), ink, ol * 0.6f);
            for (int k = 0; k < 6; ++k) disc(t, sf::Vector2f(x - 22.f * s + 9.f * s * (float)k, fy - 46.f * s - 2.f * s * (float)(k % 2)), 5.f * s, C(250, 200, 60), ink, ol * 0.5f);
            break;
        }
        case Prop::Banner: {
            sf::Vector2f b[5] = {sf::Vector2f(x - 14.f * s, top + 8.f * s), sf::Vector2f(x + 14.f * s, top + 8.f * s), sf::Vector2f(x + 14.f * s, fy - 40.f * s),
                                 sf::Vector2f(x, fy - 52.f * s), sf::Vector2f(x - 14.f * s, fy - 40.f * s)};
            poly(t, b, 5, C(150, 36, 52), ink, ol);
            disc(t, sf::Vector2f(x, top + 34.f * s), 7.f * s, C(250, 200, 60), ink, ol * 0.6f);
            break;
        }
        default: break;
    }
}

// which props each theme uses, chosen by index (a function, not a global table)
int propFor(int theme, int idx) {
    switch (theme) {
        case BuildingTheme::Mansion: { const int k[7] = {Prop::Stairs, Prop::Window, Prop::Books, Prop::Painting, Prop::Door, Prop::Lamp, Prop::Couch}; return k[idx % 7]; }
        case BuildingTheme::Lab: { const int k[7] = {Prop::Lift, Prop::Capsule, Prop::LabTable, Prop::Hazard, Prop::FuseBox, Prop::Stairs, Prop::Capsule}; return k[idx % 7]; }
        case BuildingTheme::Fortress: { const int k[7] = {Prop::Stairs, Prop::Banner, Prop::Chest, Prop::Door, Prop::Banner, Prop::Chest, Prop::Painting}; return k[idx % 7]; }
        default: { const int k[10] = {Prop::Door, Prop::Desk, Prop::Lift, Prop::Books, Prop::Plant, Prop::Cooler, Prop::Desk, Prop::Couch, Prop::Painting, Prop::Lamp}; return k[idx % 10]; }
    }
}

int themeOf(int act) { return act == 2 ? BuildingTheme::Mansion : act == 3 ? BuildingTheme::Lab : act == 4 ? BuildingTheme::Fortress : BuildingTheme::Office; }

int rowsFor(int h) { int r = h / 120; return r < 3 ? 3 : r > 5 ? 5 : r; }

// patroller assigned to a floor: a different mix per act
int patrolKind(int theme, int row, int variant) {
    switch (theme) {
        case BuildingTheme::Mansion: { const int k[3] = {Patrol::Soldier, Patrol::Guard, Patrol::Cop}; return k[(row + variant) % 3]; }
        case BuildingTheme::Lab: { const int k[3] = {Patrol::Scientist, Patrol::Robot, Patrol::Soldier}; return k[(row + variant) % 3]; }
        case BuildingTheme::Fortress: { const int k[4] = {Patrol::Mummy, Patrol::Robot, Patrol::Gangster, Patrol::Soldier}; return k[(row + variant) % 4]; }
        default: { const int k[2] = {Patrol::Cop, Patrol::Guard}; return k[(row + variant) % 2]; }
    }
}

// where patroller `kind` is at clock time t on a floor spanning x0..x1: walks to one end, pauses, turns, walks back
void walker(int kind, double t, float x0, float x1, float phase, float& x, int& facing, bool& paused) {
    float len = x1 - x0, sp = Patrol::speed(kind) * 1.7f;
    float leg = len / sp, pause = 1.2f, cycle = 2.f * (leg + pause);
    float ph = (float)std::fmod(t + (double)phase * cycle, (double)cycle);
    paused = false;
    if (ph < leg) { x = x0 + sp * ph; facing = 1; }
    else if (ph < leg + pause) { x = x1; facing = -1; paused = true; }
    else if (ph < 2.f * leg + pause) { x = x1 - sp * (ph - leg - pause); facing = -1; }
    else { x = x0; facing = 1; paused = true; }
}

} // namespace

// =============================================================================================================================
void BuildingBackground::build(int w, int h, int act, int levelNo, unsigned seed) {
    tex_.create((unsigned)w, (unsigned)h);
    tex_.clear(sf::Color::Transparent);
    const sf::Color ink = Theme::Ink();
    const int theme = themeOf(act);
    const bool boss = levelNo >= 5;
    const float fw = (float)w, fh = (float)h;
    const int rows = rowsFor(h);
    const float rowH = fh / (float)rows, s = rowH / 130.f;
    // theme colours
    sf::Color wall, wall2, floorC, trim;
    switch (theme) {
        case BuildingTheme::Mansion: wall = C(126, 50, 68); wall2 = C(104, 40, 58); floorC = C(86, 52, 40); trim = C(214, 170, 70); break;
        case BuildingTheme::Lab: wall = C(100, 114, 130); wall2 = C(86, 100, 116); floorC = C(60, 68, 80); trim = C(70, 220, 140); break;
        case BuildingTheme::Fortress: wall = C(78, 60, 80); wall2 = C(64, 48, 68); floorC = C(120, 88, 50); trim = C(240, 190, 60); break;
        default: wall = C(222, 206, 172); wall2 = C(204, 188, 154); floorC = C(150, 108, 68); trim = C(70, 122, 180); break;
    }
    for (int r = 0; r < rows; ++r) {
        float y0 = (float)r * rowH, y1 = y0 + rowH, fy = y1 - 12.f * s;
        rect(tex_, 0.f, y0, fw, rowH, (r % 2) ? wall2 : wall);
        // wall pattern
        if (theme == BuildingTheme::Mansion) {
            for (float x = 0.f; x < fw; x += 24.f * s) rect(tex_, x, y0, 10.f * s, rowH, C(0, 0, 0, 30));
            rect(tex_, 0.f, y0 + rowH * 0.62f, fw, rowH * 0.38f, C(76, 46, 40));
            rect(tex_, 0.f, y0 + rowH * 0.62f, fw, 3.f * s, trim);
        } else if (theme == BuildingTheme::Lab) {
            for (float x = 0.f; x < fw; x += 70.f * s) rect(tex_, x, y0, 2.f * s, rowH, C(0, 0, 0, 50));
            for (float x = 8.f * s; x < fw; x += 70.f * s) { disc(tex_, sf::Vector2f(x, y0 + 12.f * s), 1.8f * s, C(60, 66, 78)); disc(tex_, sf::Vector2f(x, fy - 6.f * s), 1.8f * s, C(60, 66, 78)); }
            rect(tex_, 0.f, y0 + 8.f * s, fw, 5.f * s, trim);
        } else if (theme == BuildingTheme::Fortress) {
            for (float yy = y0 + 14.f * s; yy < y1; yy += 16.f * s) {
                rect(tex_, 0.f, yy, fw, 1.6f * s, C(0, 0, 0, 60));
                int rowIdx = (int)(yy / (16.f * s));
                for (float x = (rowIdx % 2) * 20.f * s; x < fw; x += 40.f * s) rect(tex_, x, yy, 1.6f * s, 16.f * s, C(0, 0, 0, 55));
            }
            rect(tex_, 0.f, y0 + 4.f * s, fw, 5.f * s, trim);
        } else {
            rect(tex_, 0.f, y0 + rowH * 0.50f, fw, 6.f * s, trim);                    // blue stripe of the office
            rect(tex_, 0.f, fy - 8.f * s, fw, 8.f * s, C(170, 150, 118));              // skirting board
        }
        // furniture and doors in slots along the floor
        int slots = (int)(fw / (150.f * s)) < 3 ? 3 : (int)(fw / (150.f * s));
        float slotW = fw / (float)slots;
        for (int k = 0; k < slots; ++k) {
            int idx = (int)(h01(seed, r, k) * 40.f) + r * 3 + k;
            int kind = propFor(theme, idx);
            if (k == 0 && (r % 2) == 0) kind = theme == BuildingTheme::Lab ? Prop::Lift : Prop::Stairs;         // stairs / lifts at the ends like the reference
            if (k == slots - 1 && (r % 2) == 1) kind = theme == BuildingTheme::Lab ? Prop::Lift : Prop::Stairs;
            drawProp(tex_, kind, slotW * ((float)k + 0.5f), fy, s, y0, seed + (unsigned)(r * 31 + k));
        }
        // room dividers: thin posts so the floor reads as separate rooms
        for (int k = 1; k < slots; k += 2) rect(tex_, slotW * (float)k - 3.f * s, y0, 6.f * s, rowH - 12.f * s, C(0, 0, 0, 55));
        // floor slab and ceiling slab
        rect(tex_, 0.f, fy, fw, 12.f * s, floorC);
        rect(tex_, 0.f, fy, fw, 2.5f * s, ink);
        for (float x = 0.f; x < fw; x += 34.f * s) rect(tex_, x, fy + 3.f * s, 1.5f * s, 9.f * s, C(0, 0, 0, 60));
        rect(tex_, 0.f, y0, fw, 4.f * s, ink);
    }
    // finale set pieces painted into the bottom / top floors
    if (boss) {
        float fy = fh - 12.f * s, yb = (float)(rows - 1) * rowH;
        if (theme == BuildingTheme::Office) {                                       // bank vault door and gold bars
            float R = rowH * 0.42f;
            disc(tex_, sf::Vector2f(fw / 2.f, fy - R - 2.f * s), R + 8.f * s, C(70, 74, 86), ink, 4.f * s);
            disc(tex_, sf::Vector2f(fw / 2.f, fy - R - 2.f * s), R * 0.78f, C(150, 158, 176), ink, 3.f * s);
            for (int i = 0; i < 12; ++i) {
                float a = (float)i * pi() / 6.f;
                disc(tex_, sf::Vector2f(fw / 2.f + (R + 2.f * s) * std::cos(a), fy - R - 2.f * s + (R + 2.f * s) * std::sin(a)), 3.f * s, C(250, 200, 60), ink, s);
            }
            for (int i = 0; i < 6; ++i) rect(tex_, fw / 2.f - R - 150.f * s + 34.f * s * (float)(i % 3), fy - 14.f * s - 14.f * s * (float)(i / 3), 30.f * s, 12.f * s, C(250, 200, 60), ink, 1.5f * s);
            for (int i = 0; i < 6; ++i) rect(tex_, fw / 2.f + R + 50.f * s + 34.f * s * (float)(i % 3), fy - 14.f * s - 14.f * s * (float)(i / 3), 30.f * s, 12.f * s, C(250, 200, 60), ink, 1.5f * s);
        } else if (theme == BuildingTheme::Mansion) {                              // a giant moonlit window across the roof floor
            float wx = fw * 0.5f - 150.f * s, wy = 10.f * s;
            rect(tex_, wx, wy, 300.f * s, rowH - 24.f * s, C(20, 26, 66), ink, 4.f * s);
            for (int i = 0; i < 26; ++i) disc(tex_, sf::Vector2f(wx + 8.f * s + h01(seed, i, 3) * 284.f * s, wy + 8.f * s + h01(seed, i, 4) * (rowH - 40.f * s)), (0.8f + 1.6f * h01(seed, i, 5)) * s, C(255, 255, 224));
            disc(tex_, sf::Vector2f(wx + 220.f * s, wy + 44.f * s), 30.f * s, C(255, 246, 196));
            disc(tex_, sf::Vector2f(wx + 234.f * s, wy + 36.f * s), 27.f * s, C(20, 26, 66));
            rect(tex_, wx + 148.f * s, wy, 4.f * s, rowH - 24.f * s, C(110, 74, 44));
            (void)yb;
        } else if (theme == BuildingTheme::Lab) {                                  // enormous glowing reactor tube
            float cx = fw / 2.f, tw = 90.f * s, th = rowH * 0.78f;
            rect(tex_, cx - tw / 2.f, fy - th, tw, th, C(60, 230, 140, 170), ink, 3.f * s);
            rect(tex_, cx - tw / 2.f - 8.f * s, fy - th - 12.f * s, tw + 16.f * s, 14.f * s, C(110, 116, 130), ink, 2.5f * s);
            rect(tex_, cx - tw / 2.f - 8.f * s, fy - 4.f * s, tw + 16.f * s, 14.f * s, C(110, 116, 130), ink, 2.5f * s);
        } else {                                                                    // fortress: heaps of gold and a crown on a pedestal
            float cx = fw / 2.f;
            for (int i = 0; i < 46; ++i) disc(tex_, sf::Vector2f(cx - 180.f * s + h01(seed, i, 6) * 360.f * s, fy - 4.f * s - h01(seed, i, 7) * 26.f * s), 7.f * s, C(250, 200, 60), ink, 1.2f * s);
            rect(tex_, cx - 26.f * s, fy - 46.f * s, 52.f * s, 46.f * s, C(190, 170, 140), ink, 2.5f * s);
            sf::Vector2f cr[9] = {sf::Vector2f(cx - 26.f * s, fy - 50.f * s), sf::Vector2f(cx - 26.f * s, fy - 78.f * s), sf::Vector2f(cx - 14.f * s, fy - 62.f * s), sf::Vector2f(cx - 7.f * s, fy - 88.f * s),
                                  sf::Vector2f(cx, fy - 66.f * s), sf::Vector2f(cx + 7.f * s, fy - 88.f * s), sf::Vector2f(cx + 14.f * s, fy - 62.f * s), sf::Vector2f(cx + 26.f * s, fy - 78.f * s),
                                  sf::Vector2f(cx + 26.f * s, fy - 50.f * s)};
            poly(tex_, cr, 9, C(250, 206, 60), ink, 2.5f * s);
        }
    }
    rect(tex_, 0.f, 0.f, fw, 5.f, ink);
    rect(tex_, 0.f, fh - 5.f, fw, 5.f, ink);
    rect(tex_, 0.f, 0.f, 5.f, fh, ink);
    rect(tex_, fw - 5.f, 0.f, 5.f, fh, ink);
    tex_.display();
}

void BuildingBackground::draw(sf::RenderTarget& t, sf::FloatRect r, int act, int levelNo, unsigned seed, double time, const BuildingState& st) {
    int w = (int)r.width, h = (int)r.height;
    if (w < 80 || h < 80) return;
    if (act < 1 || act > 4) act = 1;
    if (levelNo < 1) levelNo = 1;
    if (levelNo > 5) levelNo = 5;
    if (w != w_ || h != h_ || act != act_ || levelNo != level_ || seed != seed_) {
        build(w, h, act, levelNo, seed);
        w_ = w; h_ = h; act_ = act; level_ = levelNo; seed_ = seed;
    }
    const float alert = st.alert < 0.f ? 0.f : st.alert > 1.f ? 1.f : st.alert;
    const bool lost = st.outcome == 2, won = st.outcome == 1;
    // two clocks: animations stop completely while time is frozen; patrollers also stop once the level is won, walk at a calm pace
    // when the alarm is low and speed up as it fills (frantic when lost)
    double dt = last_ < 0 ? 0.0 : time - last_;
    if (dt < 0.0 || dt > 0.25) dt = 0.0;
    last_ = time;
    if (st.bump) bumpLeft_ = 1.5;                                    // every alarm rise starts a short reaction here
    else if (!st.frozen && bumpLeft_ > 0.0) bumpLeft_ -= dt;
    const bool reacting = bumpLeft_ > 0.0;
    if (!st.frozen) anim_ += dt;
    if (!st.frozen && !won) clock_ += dt * (0.5 + 1.1 * (double)alert + (lost ? 0.8 : 0.0) + (reacting ? 0.9 : 0.0));
    const double at = anim_;
    const int theme = themeOf(act);
    const bool boss = levelNo >= 5;
    const float fw = (float)w, fh = (float)h, ox = r.left, oy = r.top;
    const int rows = rowsFor(h);
    const float rowH = fh / (float)rows, s = rowH / 130.f;

    sf::Sprite sp(tex_.getTexture());
    sp.setPosition(ox, oy);
    t.draw(sp);

    // scenery that moves: ceiling cameras (off in ghost mode), lasers (off in ghost mode), torches and portals
    for (int row = 0; row < rows; ++row) {
        float y0 = oy + (float)row * rowH, fy = y0 + rowH - 12.f * s;
        if ((h01(seed, row, 77) < 0.55f || boss)) {
            float cx = ox + fw * (0.2f + 0.6f * h01(seed, row, 78));
            float sw = 0.5f * (float)std::sin(at * 0.5 + (double)row);
            sf::Vector2f cam(cx, y0 + 12.f * s);
            sf::Vector2f dir(std::sin(sw), std::cos(sw));
            sf::Vector2f nrm(-dir.y, dir.x);
            if (!st.ghost) {
                sf::Color beam = (alert > 0.6f || reacting) ? C(255, 110, 90, 70) : C(110, 255, 140, 46);      // beams turn red when the alarm is high
                cone(t, cam, cam + dir * (rowH * 0.95f) + nrm * (rowH * 0.26f), cam + dir * (rowH * 0.95f) - nrm * (rowH * 0.26f), beam);
            }
            rect(t, cx - 9.f * s, y0 + 4.f * s, 18.f * s, 11.f * s, C(70, 76, 88), Theme::Ink(), 1.6f * s);
            bool on = !st.ghost && ((alert > 0.6f || reacting) ? (int)(at * 3.0) % 2 == 0 : true);
            disc(t, cam + sf::Vector2f(0.f, 2.f * s), 3.f * s, on ? C(255, 70, 60) : C(90, 36, 36));
        }
        if (!st.ghost && (theme == BuildingTheme::Mansion || theme == BuildingTheme::Lab) && h01(seed, row, 91) < 0.6f) {
            float pulse = 0.55f + 0.45f * (float)std::sin(at * 2.0 + row);
            float ly = fy - 26.f * s;
            rect(t, ox + 8.f * s, ly - 6.f * s, 8.f * s, 12.f * s, C(60, 60, 70), Theme::Ink(), 1.4f * s);
            rect(t, ox + fw - 16.f * s, ly - 6.f * s, 8.f * s, 12.f * s, C(60, 60, 70), Theme::Ink(), 1.4f * s);
            rect(t, ox + 16.f * s, ly - 0.8f * s, fw - 32.f * s, 1.6f * s, C(255, 150, 150, (int)(160 * pulse)));
        }
        if (theme == BuildingTheme::Fortress) {
            Dungeon::torch(t, sf::Vector2f(ox + fw * 0.33f, y0 + rowH * 0.45f), 0.55f * s * 1.6f, at, (float)row, 0);
            Dungeon::torch(t, sf::Vector2f(ox + fw * 0.77f, y0 + rowH * 0.45f), 0.55f * s * 1.6f, at, (float)row + 2.f, 0);
            if (row == rows - 2 || boss) Dungeon::portal(t, sf::Vector2f(ox + fw * 0.62f, fy - 40.f * s), 0.8f * s * 1.3f, at);
        }
    }

    // patrollers: one (two on later levels, two everywhere on the finale) per floor, smaller than before so they stay in the background
    for (int row = 0; row < rows; ++row) {
        float fy = oy + (float)row * rowH + rowH - 12.f * s;
        int count = boss ? 2 : (levelNo >= 4 && row % 2 == 1) ? 2 : 1;
        for (int k = 0; k < count; ++k) {
            int kind = patrolKind(theme, row, k * 2 + levelNo + (int)(seed % 3u));
            float x; int facing; bool paused;
            walker(kind, clock_, ox + 40.f, ox + fw - 40.f, h01(seed, row, 5 + k), x, facing, paused);
            float sc = rowH * 0.58f / 72.f;
            Patrol::draw(t, kind, sf::Vector2f(x, fy + 1.f), sc, clock_ + row * 0.7 + k, facing);
            bool alarmed = !st.ghost && !won && (reacting || alert > 0.75f || lost);
            if (alarmed && (int)(at * 2.5) % 2 == 0) {                               // slow flashing "!" over the head
                float bx = x, by = fy - rowH * 0.74f;
                rect(t, bx - 2.5f * s, by - 12.f * s, 5.f * s, 12.f * s, C(255, 60, 50), Theme::Ink(), 1.4f * s);
                disc(t, sf::Vector2f(bx, by + 5.f * s), 3.f * s, C(255, 60, 50), Theme::Ink(), 1.4f * s);
            }
        }
    }

    // finale extras: the set piece is always there, but the flashing sirens and searchlights only wake up once the alarm is high
    if (boss && alert > 0.5f && !st.frozen) {
        float k = (alert - 0.5f) * 2.f;
        for (int i = 0; i < 5; ++i) {
            bool on = ((int)(at * 2.0) + i) % 2 == 0;
            float lx = ox + fw * (0.1f + 0.2f * (float)i);
            disc(t, sf::Vector2f(lx, oy + 12.f), 6.f, on ? C(255, 50, 40) : C(110, 24, 24), Theme::Ink(), 2.f);
            if (on) cone(t, sf::Vector2f(lx, oy + 12.f), sf::Vector2f(lx - 46.f, oy + rowH), sf::Vector2f(lx + 46.f, oy + rowH), C(255, 60, 50, (int)(60 * k)));
        }
        for (int q = 0; q < 2; ++q) {
            float a = (float)std::sin(at * 0.6 + q * 2.2) * 0.8f;
            sf::Vector2f src(ox + (q == 0 ? 12.f : fw - 12.f), oy + 10.f);
            sf::Vector2f dir(std::sin(a) * (q == 0 ? 1.f : -1.f) + (q == 0 ? 0.6f : -0.6f), 1.f);
            float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            dir.x /= len; dir.y /= len;
            sf::Vector2f nrm(-dir.y, dir.x);
            cone(t, src, src + dir * fh * 1.2f + nrm * 70.f, src + dir * fh * 1.2f - nrm * 70.f, C(255, 250, 200, (int)(60 * k)));
        }
    }
    if (boss && theme == BuildingTheme::Lab && !st.frozen && alert > 0.3f) {        // electric arcs around the reactor
        float cx = ox + fw / 2.f, fy = oy + fh - 12.f * s;
        for (int a = 0; a < 3; ++a) {
            sf::Vector2f p = sf::Vector2f(cx + (a - 1) * 30.f * s, fy - 14.f * s);
            for (int sgm = 0; sgm < 6; ++sgm) {
                sf::Vector2f q(p.x + 12.f * s * (float)std::sin(at * 14.0 + sgm * 2.3 + a), p.y - 14.f * s);
                line(t, p, q, 2.f * s, C(190, 255, 220, (int)(120 * (0.5 + 0.5 * std::sin(at * 7.0 + a)))));
                p = q;
            }
        }
    }
    if (boss && theme == BuildingTheme::Fortress)
        drawGlow(t, sf::FloatRect(ox + fw * 0.3f, oy + fh - rowH * 0.9f, fw * 0.4f, rowH * 0.8f), 60.f, Theme::Gold(), 0.12f + 0.06f * (float)std::sin(at * 1.2));
    // the game's state tints the whole picture
    if (lost) rect(t, ox, oy, fw, fh, C(255, 30, 30, (int)(50 + 20 * std::sin(at * 6.0))));                    // alarm full: red alert
    else if (alert > 0.75f) rect(t, ox, oy, fw, fh, C(255, 30, 30, (int)(14 + 14 * std::sin(at * 4.0) + 14)));  // nearly full: soft red pulse
    if (won) rect(t, ox, oy, fw, fh, C(255, 220, 120, 22));                                                      // cleared: warm calm light
    if (st.frozen) rect(t, ox, oy, fw, fh, C(120, 200, 255, 46));                                               // TIMEFREEZE: icy
    if (st.ghost) rect(t, ox, oy, fw, fh, C(150, 170, 255, 26));                                                // GHOSTMODE: pale blue
    // dark veil: heavy when calm (the puzzle is the focus), a little lighter as the alarm fills
    rect(t, ox, oy, fw, fh, C(10, 6, 8, (int)(158 - 40 * alert)));
}
