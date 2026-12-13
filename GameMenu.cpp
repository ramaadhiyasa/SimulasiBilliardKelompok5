#include "GameMenu.h"
#include "UI.h"
#include "VectorMath.h"
#include <cmath>

namespace {

const float SCREEN_W = 1280.f;
const float SCREEN_H = 720.f;
const float CX = SCREEN_W / 2.f;

const float STEP_W = 10.f;
const float STEP_GAP = 2.f;
const float STEP_H = 18.f;
const int STEPS = 10;
const float BTN = 28.f;

sf::FloatRect plusRect(const sf::FloatRect& r) {
    return sf::FloatRect(r.left + r.width - 18.f - 44.f - 10.f - BTN,
                         r.top + (r.height - BTN) / 2.f, BTN, BTN);
}

float trackWidth() {
    return STEP_W * STEPS + STEP_GAP * (STEPS - 1);
}

sf::FloatRect trackRect(const sf::FloatRect& r) {
    sf::FloatRect p = plusRect(r);
    return sf::FloatRect(p.left - 10.f - trackWidth(), r.top + (r.height - STEP_H) / 2.f,
                         trackWidth(), STEP_H);
}

sf::FloatRect minusRect(const sf::FloatRect& r) {
    sf::FloatRect t = trackRect(r);
    return sf::FloatRect(t.left - 10.f - BTN, r.top + (r.height - BTN) / 2.f, BTN, BTN);
}

sf::FloatRect stepRect(const sf::FloatRect& r, int i) {
    sf::FloatRect t = trackRect(r);
    return sf::FloatRect(t.left + (float)i * (STEP_W + STEP_GAP), t.top, STEP_W, STEP_H);
}

sf::FloatRect switchRect(const sf::FloatRect& r) {
    return sf::FloatRect(r.left + r.width - 20.f - 50.f, r.top + (r.height - 26.f) / 2.f, 50.f, 26.f);
}

std::vector<std::string> wrapText(const std::string& s, unsigned size, float maxW) {
    std::vector<std::string> lines;
    std::string line;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t sp = s.find(' ', pos);
        std::string word = (sp == std::string::npos) ? s.substr(pos) : s.substr(pos, sp - pos);
        pos = (sp == std::string::npos) ? s.size() : sp + 1;

        std::string trial = line.empty() ? word : line + " " + word;
        sf::Text t(trial, UI::regular(), size);
        if (t.getLocalBounds().width > maxW && !line.empty()) {
            lines.push_back(line);
            line = word;
        } else {
            line = trial;
        }
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

}

GameMenu::GameMenu(Settings& s)
    : settings(&s), mode(MENU_MAIN), backMode(MENU_MAIN), returnFocus(ID_OPTIONS),
      selectedIndex(0), winner(0), reason("") {
    scores[0] = scores[1] = 0;

    backdrop.setPrimitiveType(sf::Quads);
    backdrop.resize(4);
    backdrop[0] = sf::Vertex(sf::Vector2f(0.f, 0.f), sf::Color(8, 15, 26));
    backdrop[1] = sf::Vertex(sf::Vector2f(SCREEN_W, 0.f), sf::Color(12, 22, 38));
    backdrop[2] = sf::Vertex(sf::Vector2f(SCREEN_W, SCREEN_H), sf::Color(7, 13, 23));
    backdrop[3] = sf::Vertex(sf::Vector2f(0.f, SCREEN_H), sf::Color(10, 18, 31));

    const int seg = 48;
    glow.setPrimitiveType(sf::TriangleFan);
    glow.resize((size_t)(seg + 2));
    glow[0] = sf::Vertex(sf::Vector2f(CX, 330.f), sf::Color(22, 96, 70, 120));
    for (int i = 0; i <= seg; ++i) {
        float a = 2.f * VectorMath::PI * (float)i / (float)seg;
        glow[(size_t)(i + 1)] = sf::Vertex(
            sf::Vector2f(CX + 620.f * std::cos(a), 330.f + 420.f * std::sin(a)),
            sf::Color(22, 96, 70, 0));
    }

    rebuild();
}

void GameMenu::setMode(MenuMode m) {
    mode = m;
    backMode = MENU_MAIN;
    selectedIndex = 0;
    rebuild();
}

void GameMenu::setResult(int winnerIndex, const Player players[2], const std::string& why) {
    winner = (winnerIndex == 1) ? 1 : 0;
    for (int i = 0; i < 2; ++i) {
        names[i] = players[i].getName();
        scores[i] = players[i].getScore();
    }
    reason = why;
    if (mode == MENU_RESULT) rebuild();
}

bool GameMenu::isSubScreen() const {
    return mode == MENU_OPTIONS || mode == MENU_HOWTO;
}

void GameMenu::addItem(ItemId id, ItemKind kind, const std::string& label,
                       float x, float y, float w, float h, bool primary) {
    Item it;
    it.id = id;
    it.kind = kind;
    it.label = label;
    it.rect = sf::FloatRect(x, y, w, h);
    it.primary = primary;
    items.push_back(it);
}

void GameMenu::rebuild() {
    items.clear();

    switch (mode) {
        case MENU_MAIN: {
            const float w = 360.f, h = 52.f, gap = 12.f;
            float y = 352.f;
            float x = CX - w / 2.f;
            addItem(ID_START,   ITEM_BUTTON, "Mulai Permainan", x, y, w, h, true);  y += h + gap;
            addItem(ID_OPTIONS, ITEM_BUTTON, "Opsi",            x, y, w, h, false); y += h + gap;
            addItem(ID_HOWTO,   ITEM_BUTTON, "Cara Bermain",    x, y, w, h, false); y += h + gap;
            addItem(ID_QUIT,    ITEM_BUTTON, "Keluar",          x, y, w, h, false);
            break;
        }

        case MENU_PAUSE: {
            const float w = 340.f, h = 48.f, gap = 10.f;
            float cardW = 420.f, cardH = 96.f + 5.f * h + 4.f * gap + 36.f;
            card = sf::FloatRect((SCREEN_W - cardW) / 2.f, (SCREEN_H - cardH) / 2.f, cardW, cardH);
            cardTitle = "Permainan Dijeda";
            float x = CX - w / 2.f;
            float y = card.top + 96.f;
            addItem(ID_RESUME,  ITEM_BUTTON, "Lanjutkan",       x, y, w, h, true);  y += h + gap;
            addItem(ID_RESTART, ITEM_BUTTON, "Mulai Ulang",     x, y, w, h, false); y += h + gap;
            addItem(ID_OPTIONS, ITEM_BUTTON, "Opsi",            x, y, w, h, false); y += h + gap;
            addItem(ID_HOWTO,   ITEM_BUTTON, "Cara Bermain",    x, y, w, h, false); y += h + gap;
            addItem(ID_TO_MENU, ITEM_BUTTON, "Kembali ke Menu", x, y, w, h, false);
            break;
        }

        case MENU_RESULT: {
            const float w = 340.f, h = 48.f, gap = 10.f;
            float cardW = 520.f, cardH = 306.f + 2.f * h + gap + 34.f;
            card = sf::FloatRect((SCREEN_W - cardW) / 2.f, (SCREEN_H - cardH) / 2.f, cardW, cardH);
            float x = CX - w / 2.f;
            float y = card.top + 306.f;
            addItem(ID_PLAY_AGAIN, ITEM_BUTTON, "Main Lagi",       x, y, w, h, true);  y += h + gap;
            addItem(ID_TO_MENU,    ITEM_BUTTON, "Kembali ke Menu", x, y, w, h, false);
            break;
        }

        case MENU_OPTIONS: {
            const float rowW = 440.f, rowH = 64.f, gap = 12.f, h = 48.f;
            float cardW = 520.f, cardH = 96.f + 2.f * rowH + gap + 28.f + h + 34.f;
            card = sf::FloatRect((SCREEN_W - cardW) / 2.f, (SCREEN_H - cardH) / 2.f, cardW, cardH);
            cardTitle = "Opsi";
            float x = CX - rowW / 2.f;
            float y = card.top + 96.f;
            addItem(ID_VOLUME, ITEM_SLIDER, "Volume Suara",      x, y, rowW, rowH, false); y += rowH + gap;
            addItem(ID_GUIDE,  ITEM_TOGGLE, "Garis Bantu Bidik", x, y, rowW, rowH, false); y += rowH + 28.f;
            addItem(ID_BACK,   ITEM_BUTTON, "Kembali",           CX - 170.f, y, 340.f, h, true);
            break;
        }

        case MENU_HOWTO: {
            float cardW = 860.f, cardH = 520.f;
            card = sf::FloatRect((SCREEN_W - cardW) / 2.f, (SCREEN_H - cardH) / 2.f, cardW, cardH);
            cardTitle = "Cara Bermain";
            addItem(ID_BACK, ITEM_BUTTON, "Kembali", CX - 170.f, card.top + cardH - 34.f - 48.f,
                    340.f, 48.f, true);
            break;
        }
    }

    if (selectedIndex < 0 || selectedIndex >= (int)items.size()) selectedIndex = 0;
}

void GameMenu::openSub(MenuMode m, ItemId from) {
    backMode = mode;
    returnFocus = from;
    mode = m;
    selectedIndex = 0;
    rebuild();
}

void GameMenu::goBack() {
    mode = backMode;
    rebuild();
    selectedIndex = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].id == returnFocus) selectedIndex = (int)i;
    }
}

void GameMenu::setVolume(int v) {
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    settings->volume = v;
}

MenuAction GameMenu::activate(int index) {
    if (index < 0 || index >= (int)items.size()) return ACTION_NONE;

    switch (items[(size_t)index].id) {
        case ID_START:      return ACTION_START;
        case ID_QUIT:       return ACTION_QUIT;
        case ID_RESUME:     return ACTION_RESUME;
        case ID_RESTART:    return ACTION_RESTART;
        case ID_TO_MENU:    return ACTION_TO_MENU;
        case ID_PLAY_AGAIN: return ACTION_PLAY_AGAIN;
        case ID_OPTIONS:    openSub(MENU_OPTIONS, ID_OPTIONS); return ACTION_NAVIGATE;
        case ID_HOWTO:      openSub(MENU_HOWTO, ID_HOWTO);     return ACTION_NAVIGATE;
        case ID_BACK:       goBack();                          return ACTION_NAVIGATE;
        case ID_VOLUME:
            setVolume(settings->volume >= 100 ? 0 : settings->volume + 10);
            return ACTION_SETTINGS_CHANGED;
        case ID_GUIDE:
            settings->aimGuide = !settings->aimGuide;
            return ACTION_SETTINGS_CHANGED;
    }
    return ACTION_NONE;
}

MenuAction GameMenu::adjust(int index, int direction) {
    if (index < 0 || index >= (int)items.size()) return ACTION_NONE;

    ItemId id = items[(size_t)index].id;
    if (id == ID_VOLUME) {
        int before = settings->volume;
        setVolume(before + 10 * direction);
        return (settings->volume != before) ? ACTION_SETTINGS_CHANGED : ACTION_NONE;
    }
    if (id == ID_GUIDE) {
        bool want = (direction > 0);
        if (settings->aimGuide != want) {
            settings->aimGuide = want;
            return ACTION_SETTINGS_CHANGED;
        }
    }
    return ACTION_NONE;
}

int GameMenu::itemAt(float x, float y) const {
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].rect.contains(x, y)) return (int)i;
    }
    return -1;
}

MenuAction GameMenu::clickAt(float x, float y) {
    int idx = itemAt(x, y);
    if (idx < 0) return ACTION_NONE;
    selectedIndex = idx;
    const Item& it = items[(size_t)idx];

    if (it.kind == ITEM_SLIDER) {
        int before = settings->volume;
        if (minusRect(it.rect).contains(x, y)) {
            setVolume(before - 10);
        } else if (plusRect(it.rect).contains(x, y)) {
            setVolume(before + 10);
        } else {
            for (int i = 0; i < STEPS; ++i) {
                sf::FloatRect s = stepRect(it.rect, i);
                s.left -= STEP_GAP / 2.f;
                s.width += STEP_GAP;
                s.top -= 8.f;
                s.height += 16.f;
                if (s.contains(x, y)) {
                    int v = (i + 1) * 10;
                    setVolume((before == v && v == 10) ? 0 : v);
                    break;
                }
            }
        }
        return (settings->volume != before) ? ACTION_SETTINGS_CHANGED : ACTION_NONE;
    }
    return activate(idx);
}

MenuAction GameMenu::handleInput(const sf::Event& e) {
    int n = (int)items.size();
    if (n == 0) return ACTION_NONE;

    switch (e.type) {
        case sf::Event::KeyPressed:
            switch (e.key.code) {
                case sf::Keyboard::Up:
                case sf::Keyboard::W:
                    selectedIndex = (selectedIndex + n - 1) % n;
                    break;
                case sf::Keyboard::Down:
                case sf::Keyboard::S:
                    selectedIndex = (selectedIndex + 1) % n;
                    break;
                case sf::Keyboard::Left:
                case sf::Keyboard::A:
                    return adjust(selectedIndex, -1);
                case sf::Keyboard::Right:
                case sf::Keyboard::D:
                    return adjust(selectedIndex, +1);
                case sf::Keyboard::Return:
                case sf::Keyboard::Space:
                    return activate(selectedIndex);
                case sf::Keyboard::Escape:
                    if (isSubScreen()) {
                        goBack();
                        return ACTION_NAVIGATE;
                    }
                    break;
                default:
                    break;
            }
            break;

        case sf::Event::MouseMoved: {
            int idx = itemAt((float)e.mouseMove.x, (float)e.mouseMove.y);
            if (idx >= 0) selectedIndex = idx;
            break;
        }

        case sf::Event::MouseButtonPressed:
            if (e.mouseButton.button == sf::Mouse::Left)
                return clickAt((float)e.mouseButton.x, (float)e.mouseButton.y);
            break;

        default:
            break;
    }
    return ACTION_NONE;
}

void GameMenu::drawBackdrop(sf::RenderWindow& w) const {
    bool overMainBg = (mode == MENU_MAIN) || (isSubScreen() && backMode == MENU_MAIN);
    if (overMainBg) {
        w.draw(backdrop);
        w.draw(glow);
    }

    if (mode != MENU_MAIN) {
        sf::RectangleShape dim(sf::Vector2f(SCREEN_W, SCREEN_H));
        dim.setFillColor(overMainBg ? sf::Color(5, 10, 18, 150) : sf::Color(5, 10, 18, 190));
        w.draw(dim);
    }
}

void GameMenu::drawCard(sf::RenderWindow& w, const sf::FloatRect& r) const {
    for (int i = 3; i >= 1; --i) {
        float grow = (float)i * 6.f;
        w.draw(UI::roundedRect(r.left - grow, r.top - grow + 10.f, r.width + 2.f * grow,
                               r.height + 2.f * grow, 18.f + grow,
                               sf::Color(0, 0, 0, (sf::Uint8)(34 / i + 10))));
    }

    sf::ConvexShape body = UI::roundedRect(r.left, r.top, r.width, r.height, 18.f, UI::Palette::panel());
    body.setOutlineThickness(1.5f);
    body.setOutlineColor(UI::Palette::border());
    w.draw(body);

    sf::RectangleShape accent(sf::Vector2f(56.f, 3.f));
    accent.setPosition(r.left + r.width / 2.f - 28.f, r.top + 1.f);
    accent.setFillColor(UI::Palette::gold());
    w.draw(accent);
}

void GameMenu::drawButton(sf::RenderWindow& w, const Item& it, bool selected) const {
    const sf::FloatRect& r = it.rect;
    sf::Color fill, border, text;

    if (it.primary) {
        fill = selected ? sf::Color(250, 206, 96) : UI::Palette::gold();
        border = selected ? sf::Color(255, 232, 160) : UI::Palette::gold();
        text = sf::Color(22, 28, 38);
    } else if (selected) {
        fill = UI::Palette::panelHover();
        border = UI::Palette::gold();
        text = UI::Palette::textMain();
    } else {
        fill = sf::Color(22, 36, 56);
        border = UI::Palette::border();
        text = sf::Color(206, 218, 234);
    }

    sf::ConvexShape btn = UI::roundedRect(r.left, r.top, r.width, r.height, 11.f, fill);
    btn.setOutlineThickness(1.5f);
    btn.setOutlineColor(border);
    w.draw(btn);
    w.draw(UI::textCentered(it.label, true, 18, text, r.left + r.width / 2.f, r.top + r.height / 2.f - 1.f));
}

void GameMenu::drawSliderRow(sf::RenderWindow& w, const Item& it, bool selected) const {
    const sf::FloatRect& r = it.rect;
    sf::ConvexShape row = UI::roundedRect(r.left, r.top, r.width, r.height, 11.f,
                                          selected ? UI::Palette::panelHover() : sf::Color(22, 36, 56));
    row.setOutlineThickness(1.5f);
    row.setOutlineColor(selected ? UI::Palette::gold() : UI::Palette::border());
    w.draw(row);

    w.draw(UI::textLeft(it.label, true, 17, UI::Palette::textMain(), r.left + 20.f, r.top + r.height / 2.f - 1.f));

    sf::FloatRect parts[2] = { minusRect(r), plusRect(r) };
    for (int i = 0; i < 2; ++i) {
        sf::ConvexShape b = UI::roundedRect(parts[i].left, parts[i].top, parts[i].width, parts[i].height,
                                            8.f, sf::Color(34, 52, 78));
        w.draw(b);
        float cx = parts[i].left + parts[i].width / 2.f;
        float cy = parts[i].top + parts[i].height / 2.f;
        sf::RectangleShape h(sf::Vector2f(12.f, 2.f));
        h.setOrigin(6.f, 1.f);
        h.setPosition(cx, cy);
        h.setFillColor(UI::Palette::textMain());
        w.draw(h);
        if (i == 1) {
            sf::RectangleShape v(sf::Vector2f(2.f, 12.f));
            v.setOrigin(1.f, 6.f);
            v.setPosition(cx, cy);
            v.setFillColor(UI::Palette::textMain());
            w.draw(v);
        }
    }

    int filled = settings->volume / 10;
    for (int i = 0; i < STEPS; ++i) {
        sf::FloatRect s = stepRect(r, i);
        sf::RectangleShape blk(sf::Vector2f(s.width, s.height));
        blk.setPosition(s.left, s.top);
        blk.setFillColor(i < filled ? UI::Palette::gold() : sf::Color(36, 52, 76));
        w.draw(blk);
    }

    std::string val = (settings->volume == 0) ? "Mati" : VectorMath::toString(settings->volume) + "%";
    w.draw(UI::textRight(val, true, 15, settings->volume == 0 ? UI::Palette::textMuted() : UI::Palette::textMain(),
                         r.left + r.width - 18.f, r.top + r.height / 2.f - 1.f));
}

void GameMenu::drawToggleRow(sf::RenderWindow& w, const Item& it, bool selected) const {
    const sf::FloatRect& r = it.rect;
    sf::ConvexShape row = UI::roundedRect(r.left, r.top, r.width, r.height, 11.f,
                                          selected ? UI::Palette::panelHover() : sf::Color(22, 36, 56));
    row.setOutlineThickness(1.5f);
    row.setOutlineColor(selected ? UI::Palette::gold() : UI::Palette::border());
    w.draw(row);

    w.draw(UI::textLeft(it.label, true, 17, UI::Palette::textMain(), r.left + 20.f, r.top + r.height / 2.f - 1.f));

    bool on = settings->aimGuide;
    sf::FloatRect s = switchRect(r);
    w.draw(UI::roundedRect(s.left, s.top, s.width, s.height, s.height / 2.f,
                           on ? UI::Palette::good() : sf::Color(52, 68, 92)));
    float knobR = s.height / 2.f - 3.f;
    sf::CircleShape knob(knobR);
    knob.setOrigin(knobR, knobR);
    knob.setPosition(on ? s.left + s.width - s.height / 2.f : s.left + s.height / 2.f,
                     s.top + s.height / 2.f);
    knob.setFillColor(sf::Color(250, 252, 255));
    w.draw(knob);

    w.draw(UI::textRight(on ? "Aktif" : "Mati", false, 14,
                         on ? UI::Palette::good() : UI::Palette::textMuted(),
                         s.left - 14.f, r.top + r.height / 2.f - 1.f));
}

void GameMenu::drawMainHeader(sf::RenderWindow& w) const {
    static const int layout[5][3] = { {1, 0, 0}, {2, 3, 0}, {4, 9, 5}, {6, 7, 0}, {8, 0, 0} };
    static const int counts[5] = { 1, 2, 3, 2, 1 };
    const float r = 16.f;
    float dx = r * 1.7320508f + 1.5f;
    float dy = 2.f * r + 1.5f;
    float x0 = CX - 2.f * dx;
    float cy = 150.f;

    for (int c = 0; c < 5; ++c) {
        for (int k = 0; k < counts[c]; ++k) {
            float y = cy + ((float)k - (float)(counts[c] - 1) / 2.f) * dy;
            UI::drawBallIcon(w, layout[c][k], x0 + (float)c * dx, y, r);
        }
    }

    w.draw(UI::textCentered("SIMULASI BILLIARD", true, 48, UI::Palette::textMain(), CX, 268.f));
    w.draw(UI::textCentered("9-BALL", true, 15, UI::Palette::gold(), CX, 312.f));
}

void GameMenu::drawResult(sf::RenderWindow& w) const {
    float top = card.top;

    w.draw(UI::textCentered("PERMAINAN SELESAI", true, 13, UI::Palette::gold(), CX, top + 40.f));
    w.draw(UI::textCentered("PEMENANG", false, 12, UI::Palette::textMuted(), CX, top + 82.f));
    w.draw(UI::textCentered(names[winner], true, 38, UI::Palette::textMain(), CX, top + 120.f));
    w.draw(UI::textCentered(reason, false, 15, UI::Palette::textMuted(), CX, top + 164.f));

    const float tileW = 210.f, tileH = 92.f, gap = 20.f;
    float tx = CX - tileW - gap / 2.f;
    float ty = top + 192.f;
    for (int i = 0; i < 2; ++i) {
        bool win = (i == winner);
        float x = tx + (float)i * (tileW + gap);
        sf::ConvexShape tile = UI::roundedRect(x, ty, tileW, tileH, 12.f,
                                               win ? sf::Color(40, 36, 24) : sf::Color(22, 36, 56));
        tile.setOutlineThickness(1.5f);
        tile.setOutlineColor(win ? UI::Palette::gold() : UI::Palette::border());
        w.draw(tile);

        w.draw(UI::textCentered(names[i], false, 14,
                                win ? UI::Palette::gold() : UI::Palette::textMuted(), x + tileW / 2.f, ty + 26.f));
        w.draw(UI::textCentered(VectorMath::toString(scores[i]), true, 40,
                                win ? UI::Palette::gold() : UI::Palette::textMain(), x + tileW / 2.f, ty + 62.f));
    }
}

void GameMenu::drawHowTo(sf::RenderWindow& w) const {
    float left = card.left + 44.f;
    float colW = 370.f;
    float right = card.left + card.width - 44.f - colW;
    float y0 = card.top + 112.f;

    w.draw(UI::textLeft("KONTROL", true, 12, UI::Palette::gold(), left, y0));

    struct Row { const char* key; const char* desc; };
    static const Row controls[] = {
        { "Mouse",       "Arahkan stik ke bola putih" },
        { "Klik + Tarik",  "Tarik ke belakang, lepas untuk memukul" },
        { "Klik Kanan",  "Batalkan pukulan" },
        { "ESC",         "Jeda permainan" }
    };
    float y = y0 + 40.f;
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        sf::Text key = UI::textLeft(controls[i].key, true, 13, UI::Palette::textMain(), left + 12.f, y);
        float kw = key.getLocalBounds().width + 24.f;
        w.draw(UI::roundedRect(left, y - 14.f, kw, 28.f, 8.f, sf::Color(34, 52, 78)));
        w.draw(key);

        std::vector<std::string> lines = wrapText(controls[i].desc, 14, colW - 150.f);
        float ly = y - (float)(lines.size() - 1) * 9.f;
        for (size_t k = 0; k < lines.size(); ++k)
            w.draw(UI::textLeft(lines[k], false, 14, UI::Palette::textMuted(), left + 150.f, ly + (float)k * 18.f));
        y += 56.f;
    }

    sf::RectangleShape sep(sf::Vector2f(1.f, 270.f));
    sep.setPosition(card.left + card.width / 2.f, y0 - 6.f);
    sep.setFillColor(UI::Palette::border());
    w.draw(sep);

    w.draw(UI::textLeft("ATURAN BOLA 9", true, 12, UI::Palette::gold(), right, y0));

    static const char* rules[] = {
        "Bola putih harus menyentuh bola bernomor terkecil lebih dulu.",
        "Bola masuk secara sah: skor bertambah dan giliran berlanjut.",
        "Foul: lawan mendapat Ball in Hand.",
        "Tiga foul berturut-turut berarti kalah.",
        "Masukkan Bola 9 secara sah untuk menang."
    };
    y = y0 + 40.f;
    for (size_t i = 0; i < sizeof(rules) / sizeof(rules[0]); ++i) {
        sf::CircleShape num(11.f);
        num.setOrigin(11.f, 11.f);
        num.setPosition(right + 11.f, y);
        num.setFillColor(sf::Color(34, 52, 78));
        w.draw(num);
        w.draw(UI::textCentered(VectorMath::toString((int)i + 1), true, 12, UI::Palette::gold(), right + 11.f, y));

        std::vector<std::string> lines = wrapText(rules[i], 14, colW - 40.f);
        float ly = y - (float)(lines.size() - 1) * 9.f;
        for (size_t k = 0; k < lines.size(); ++k)
            w.draw(UI::textLeft(lines[k], false, 14, UI::Palette::textMain(), right + 36.f, ly + (float)k * 18.f));
        y += (lines.size() > 1 ? 52.f : 42.f);
    }
}

void GameMenu::draw(sf::RenderWindow& w) {
    drawBackdrop(w);

    if (mode == MENU_MAIN) {
        drawMainHeader(w);
    } else {
        drawCard(w, card);
        if (mode == MENU_RESULT) {
            drawResult(w);
        } else {
            w.draw(UI::textCentered(cardTitle, true, 28, UI::Palette::textMain(), CX, card.top + 52.f));
            if (mode == MENU_HOWTO) drawHowTo(w);
        }
    }

    for (size_t i = 0; i < items.size(); ++i) {
        bool selected = ((int)i == selectedIndex);
        switch (items[i].kind) {
            case ITEM_BUTTON: drawButton(w, items[i], selected);    break;
            case ITEM_SLIDER: drawSliderRow(w, items[i], selected); break;
            case ITEM_TOGGLE: drawToggleRow(w, items[i], selected); break;
        }
    }
}
