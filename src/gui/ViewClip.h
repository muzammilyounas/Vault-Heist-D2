#pragma once
#include <SFML/Graphics.hpp>

// ---------------------------------------------------------------------------
// ViewClip: while it exists, drawing is cut off outside `r` (the coordinates stay the same).  `r` is in the CURRENT view's coordinates, so it is
// also right in a resized or letterboxed window and inside a render texture.  Used for pictures inside frames (the TV screen, portraits).
// ---------------------------------------------------------------------------
struct ViewClip {
    sf::RenderTarget& t;
    sf::View old;
    ViewClip(sf::RenderTarget& target, sf::FloatRect r) : t(target), old(target.getView()) {
        sf::Vector2f size = old.getSize(), c = old.getCenter();
        sf::FloatRect vp = old.getViewport();
        float x0 = c.x - size.x / 2.f, y0 = c.y - size.y / 2.f;
        sf::View v(r);
        v.setViewport(sf::FloatRect(vp.left + vp.width * (r.left - x0) / size.x, vp.top + vp.height * (r.top - y0) / size.y,
                                    vp.width * r.width / size.x, vp.height * r.height / size.y));
        target.setView(v);
    }
    ~ViewClip() { t.setView(old); }
    ViewClip(const ViewClip&) = delete;
    ViewClip& operator=(const ViewClip&) = delete;
};

// ViewMap: while it exists, the local space (0,0)-(sw,sh) is mapped onto the screen rectangle `dst` (so a whole picture can be drawn small, clipped to `dst`).
struct ViewMap {
    sf::RenderTarget& t;
    sf::View old;
    ViewMap(sf::RenderTarget& target, sf::FloatRect dst, float sw, float sh) : t(target), old(target.getView()) {
        sf::Vector2f size = old.getSize(), c = old.getCenter();
        sf::FloatRect vp = old.getViewport();
        float x0 = c.x - size.x / 2.f, y0 = c.y - size.y / 2.f;
        sf::View v(sf::FloatRect(0.f, 0.f, sw, sh));
        v.setViewport(sf::FloatRect(vp.left + vp.width * (dst.left - x0) / size.x, vp.top + vp.height * (dst.top - y0) / size.y, vp.width * dst.width / size.x, vp.height * dst.height / size.y));
        target.setView(v);
    }
    ~ViewMap() { t.setView(old); }
    ViewMap(const ViewMap&) = delete;
    ViewMap& operator=(const ViewMap&) = delete;
};
