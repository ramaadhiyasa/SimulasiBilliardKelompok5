#include "UI.h"
#include "VectorMath.h"
#include <cmath>
#include <iostream>

namespace UI {

namespace {

float baselineOrigin(unsigned size) {
    return std::floor(0.64f * (float)size);
}

bool tryLoad(sf::Font& f, const char* const* paths, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (f.loadFromFile(paths[i])) return true;
    }
    return false;
}

}

const sf::Font& regular() {
    static sf::Font f;
    static bool tried = false;
    if (!tried) {
        tried = true;
        static const char* const paths[] = {
            "assets/Inter-Regular.otf",
            "Inter-Regular.otf",
            "assets/arial.ttf",
            "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        };
        if (!tryLoad(f, paths, sizeof(paths) / sizeof(paths[0])))
            std::cerr << "Font tidak ditemukan. Salin Inter-Regular.otf ke folder assets/." << std::endl;
    }
    return f;
}

const sf::Font& bold() {
    static sf::Font f;
    static bool tried = false;
    static bool ok = false;
    if (!tried) {
        tried = true;
        static const char* const paths[] = {
            "assets/Inter-Bold.otf",
            "Inter-Bold.otf",
            "assets/arialbd.ttf",
            "arialbd.ttf",
            "C:/Windows/Fonts/segoeuib.ttf",
            "C:/Windows/Fonts/arialbd.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
        };
        ok = tryLoad(f, paths, sizeof(paths) / sizeof(paths[0]));
    }
    return ok ? f : regular();
}

namespace Palette {
    sf::Color bgDeep()     { return sf::Color(9, 16, 27); }
    sf::Color panel()      { return sf::Color(17, 28, 44); }
    sf::Color panelHover() { return sf::Color(30, 48, 74); }
    sf::Color border()     { return sf::Color(47, 68, 96); }
    sf::Color gold()       { return sf::Color(236, 186, 70); }
    sf::Color goldSoft()   { return sf::Color(236, 186, 70, 90); }
    sf::Color textMain()   { return sf::Color(240, 245, 251); }
    sf::Color textMuted()  { return sf::Color(148, 168, 192); }
    sf::Color good()       { return sf::Color(74, 214, 140); }
    sf::Color warn()       { return sf::Color(245, 170, 60); }
    sf::Color danger()     { return sf::Color(240, 84, 80); }
}

sf::ConvexShape roundedRect(float x, float y, float w, float h, float r,
                            const sf::Color& fill) {
    const int seg = 7;
    if (r > w / 2.f) r = w / 2.f;
    if (r > h / 2.f) r = h / 2.f;

    sf::ConvexShape s;
    s.setPointCount((size_t)(4 * (seg + 1)));
    const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
    const float cy[4] = { y + r, y + h - r, y + h - r, y + r };
    const float a0[4] = { -90.f, 0.f, 90.f, 180.f };

    size_t idx = 0;
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i <= seg; ++i) {
            float a = (a0[c] + 90.f * (float)i / (float)seg) * VectorMath::PI / 180.f;
            s.setPoint(idx++, sf::Vector2f(cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)));
        }
    }
    s.setFillColor(fill);
    return s;
}

sf::Text textCentered(const std::string& str, bool useBold, unsigned size,
                      const sf::Color& color, float cx, float cy) {
    sf::Text t(str, useBold ? bold() : regular(), size);
    t.setFillColor(color);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(std::floor(b.left + b.width / 2.f), baselineOrigin(size));
    t.setPosition(std::floor(cx), std::floor(cy));
    return t;
}

sf::Text textLeft(const std::string& str, bool useBold, unsigned size,
                  const sf::Color& color, float x, float cy) {
    sf::Text t(str, useBold ? bold() : regular(), size);
    t.setFillColor(color);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(std::floor(b.left), baselineOrigin(size));
    t.setPosition(std::floor(x), std::floor(cy));
    return t;
}

sf::Text textRight(const std::string& str, bool useBold, unsigned size,
                   const sf::Color& color, float x, float cy) {
    sf::Text t(str, useBold ? bold() : regular(), size);
    t.setFillColor(color);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(std::floor(b.left + b.width), baselineOrigin(size));
    t.setPosition(std::floor(x), std::floor(cy));
    return t;
}

sf::Color ballColor(int n) {
    switch (n) {
        case 0: return sf::Color(250, 250, 245);
        case 1: return sf::Color(240, 200, 30);
        case 2: return sf::Color(30, 80, 200);
        case 3: return sf::Color(220, 40, 40);
        case 4: return sf::Color(110, 40, 160);
        case 5: return sf::Color(240, 130, 30);
        case 6: return sf::Color(30, 140, 70);
        case 7: return sf::Color(130, 30, 40);
        case 8: return sf::Color(25, 25, 25);
        default: return sf::Color(240, 200, 30);
    }
}

void drawBallIcon(sf::RenderTarget& t, int number, float cx, float cy, float r) {
    sf::Color base = (number == 9) ? sf::Color(246, 246, 240) : ballColor(number);

    sf::CircleShape body(r);
    body.setOrigin(r, r);
    body.setPosition(cx, cy);
    body.setFillColor(base);
    body.setOutlineThickness(1.f);
    body.setOutlineColor(sf::Color(0, 0, 0, 90));
    t.draw(body);

    if (number == 9) {
        float half = r * 0.55f;
        float a = std::asin(half / r);
        const int seg = 8;
        sf::ConvexShape band;
        band.setPointCount((size_t)(2 * (seg + 1)));
        size_t idx = 0;
        for (int i = 0; i <= seg; ++i) {
            float ang = -a + 2.f * a * (float)i / (float)seg;
            band.setPoint(idx++, sf::Vector2f(cx + r * std::cos(ang), cy + r * std::sin(ang)));
        }
        for (int i = 0; i <= seg; ++i) {
            float ang = VectorMath::PI - a + 2.f * a * (float)i / (float)seg;
            band.setPoint(idx++, sf::Vector2f(cx + r * std::cos(ang), cy + r * std::sin(ang)));
        }
        band.setFillColor(ballColor(9));
        t.draw(band);
    }

    if (number > 0) {
        float lr = r * 0.52f;
        sf::CircleShape label(lr);
        label.setOrigin(lr, lr);
        label.setPosition(cx, cy);
        label.setFillColor(sf::Color(250, 250, 245));
        t.draw(label);

        unsigned sz = (unsigned)(r * 0.78f);
        if (sz >= 8) {
            sf::Text n = textCentered(VectorMath::toString(number), true, sz,
                                      sf::Color(15, 18, 24), cx, cy);
            t.draw(n);
        }
    }

    float sr = r * 0.2f;
    sf::CircleShape shine(sr);
    shine.setOrigin(sr, sr);
    shine.setPosition(cx - r * 0.34f, cy - r * 0.34f);
    shine.setFillColor(sf::Color(255, 255, 255, 90));
    t.draw(shine);
}

}
