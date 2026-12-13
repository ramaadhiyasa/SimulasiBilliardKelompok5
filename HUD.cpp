#include "HUD.h"
#include "UI.h"
#include "VectorMath.h"

namespace {

const float CARD_W = 330.f;
const float CARD_H = 60.f;
const float CARD_Y = 16.f;
const float CARD_LEFT_X = 90.f;
const float CARD_RIGHT_X = 1190.f - CARD_W;

const float BADGE_W = 200.f;
const float BADGE_H = 60.f;

const float METER_X = 28.f;
const float METER_VW = 30.f;
const float METER_TOP = 118.f;
const float METER_VH = 484.f;
const float METER_CY = 652.f;
const float TOAST_CY = 694.f;

sf::Color withAlpha(const sf::Color& c, float a) {
    float v = (float)c.a * VectorMath::clamp(a, 0.f, 1.f);
    return sf::Color(c.r, c.g, c.b, (sf::Uint8)v);
}

}

HUD::HUD()
    : current(0), powerRatio(0.f), minPowerRatio(0.1f), targetBall(1),
      ballInHand(false), messageTimer(0.f), messageDuration(1.f) {
    for (int i = 0; i < 2; ++i) {
        scores[i] = 0;
        fouls[i] = 0;
    }
    names[0] = "Player 1";
    names[1] = "Player 2";
}

void HUD::init() {
}

void HUD::setMinPowerRatio(float r) {
    minPowerRatio = VectorMath::clamp(r, 0.f, 1.f);
}

void HUD::update(const Player& p1,
                 const Player& p2,
                 int cur,
                 float ratio,
                 int target,
                 int foulsP1,
                 int foulsP2,
                 bool inHand) {
    names[0] = p1.getName();
    names[1] = p2.getName();
    scores[0] = p1.getScore();
    scores[1] = p2.getScore();
    fouls[0] = foulsP1;
    fouls[1] = foulsP2;
    current = (cur < 0) ? 0 : (cur > 1 ? 1 : cur);
    powerRatio = VectorMath::clamp(ratio, 0.f, 1.f);
    targetBall = target;
    ballInHand = inHand;
}

void HUD::showMessage(const std::string& text, float seconds, const std::string& tag) {
    message = text;
    messageTag = tag;
    messageTimer = seconds;
    messageDuration = (seconds > 0.f) ? seconds : 1.f;
}

void HUD::tick(float dt) {
    if (messageTimer > 0.f) {
        messageTimer -= dt;
        if (messageTimer < 0.f) messageTimer = 0.f;
    }
}

void HUD::drawPlayerCard(sf::RenderWindow& w, int i) const {
    bool active = (i == current);
    float x = (i == 0) ? CARD_LEFT_X : CARD_RIGHT_X;
    float y = CARD_Y;

    sf::ConvexShape card = UI::roundedRect(x, y, CARD_W, CARD_H, 12.f,
                                           active ? sf::Color(24, 40, 63, 245)
                                                  : sf::Color(15, 25, 40, 225));
    card.setOutlineThickness(1.5f);
    card.setOutlineColor(active ? UI::Palette::gold() : UI::Palette::border());
    w.draw(card);

    sf::Color nameColor = active ? UI::Palette::textMain() : UI::Palette::textMuted();
    w.draw(UI::textLeft(names[i], true, 17, nameColor, x + 20.f, y + 21.f));

    if (active) {
        sf::ConvexShape pill = UI::roundedRect(x + 112.f, y + 12.f, 66.f, 18.f, 9.f,
                                               UI::Palette::gold());
        w.draw(pill);
        w.draw(UI::textCentered("GILIRAN", true, 10, sf::Color(20, 26, 36),
                                x + 145.f, y + 21.f));
    }

    w.draw(UI::textLeft("FOUL", false, 11, UI::Palette::textMuted(), x + 20.f, y + 43.f));
    for (int p = 0; p < 3; ++p) {
        sf::CircleShape pip(5.f);
        pip.setOrigin(5.f, 5.f);
        pip.setPosition(x + 68.f + (float)p * 16.f, y + 43.f);
        if (p < fouls[i]) {
            pip.setFillColor(fouls[i] >= 2 ? UI::Palette::danger() : UI::Palette::warn());
        } else {
            pip.setFillColor(sf::Color(30, 45, 66));
            pip.setOutlineThickness(1.f);
            pip.setOutlineColor(UI::Palette::border());
        }
        w.draw(pip);
    }

    w.draw(UI::textRight(VectorMath::toString(scores[i]), true, 34,
                         active ? UI::Palette::gold() : UI::Palette::textMain(),
                         x + CARD_W - 22.f, y + CARD_H / 2.f - 1.f));
}

void HUD::drawTargetBadge(sf::RenderWindow& w) const {
    float x = (1280.f - BADGE_W) / 2.f;
    float y = CARD_Y;

    sf::ConvexShape badge = UI::roundedRect(x, y, BADGE_W, BADGE_H, 12.f, sf::Color(15, 25, 40, 235));
    badge.setOutlineThickness(1.5f);
    badge.setOutlineColor(UI::Palette::border());
    w.draw(badge);

    UI::drawBallIcon(w, targetBall, x + 34.f, y + BADGE_H / 2.f, 15.f);

    w.draw(UI::textLeft("TARGET", false, 11, UI::Palette::textMuted(), x + 64.f, y + 20.f));
    w.draw(UI::textLeft("Bola " + VectorMath::toString(targetBall), true, 20,
                        UI::Palette::textMain(), x + 64.f, y + 40.f));
}

void HUD::drawPowerMeter(sf::RenderWindow& w) const {
    float x = METER_X;
    float y = METER_TOP;

    sf::ConvexShape housing = UI::roundedRect(x, y, METER_VW, METER_VH, 8.f, sf::Color(13, 22, 36, 240));
    housing.setOutlineThickness(1.5f);
    housing.setOutlineColor(UI::Palette::border());
    w.draw(housing);

    float pad = 4.f;
    float gap = 2.5f;
    float innerH = METER_VH - 2.f * pad;
    float segW = METER_VW - 2.f * pad;
    float segH = (innerH - gap * (float)(POWER_SEGMENTS - 1)) / (float)POWER_SEGMENTS;
    int active = (int)(powerRatio * (float)POWER_SEGMENTS + 0.5f);

    for (int i = 0; i < POWER_SEGMENTS; ++i) {
        sf::RectangleShape seg(sf::Vector2f(segW, segH));
        seg.setPosition(x + pad, y + pad + (float)(POWER_SEGMENTS - 1 - i) * (segH + gap));
        if (i < active) {
            float t = (float)i / (float)(POWER_SEGMENTS - 1);
            if (t < 0.45f)      seg.setFillColor(sf::Color(46, 204, 113));
            else if (t < 0.78f) seg.setFillColor(sf::Color(241, 196, 15));
            else                seg.setFillColor(sf::Color(231, 76, 60));
        } else {
            seg.setFillColor(sf::Color(28, 42, 62));
        }
        w.draw(seg);
    }

    float markY = y + pad + innerH * (1.f - minPowerRatio);
    sf::RectangleShape mark(sf::Vector2f(METER_VW + 8.f, 2.f));
    mark.setPosition(x - 4.f, markY - 1.f);
    mark.setFillColor(sf::Color(240, 245, 251, 190));
    w.draw(mark);

    float cx = x + METER_VW / 2.f;
    w.draw(UI::textCentered("POWER", true, 11, UI::Palette::textMuted(), cx, y - 14.f));
    int pct = (int)(powerRatio * 100.f + 0.5f);
    w.draw(UI::textCentered(VectorMath::toString(pct) + "%", true, 14,
                            powerRatio > 0.f ? UI::Palette::textMain() : UI::Palette::textMuted(),
                            cx, y + METER_VH + 18.f));
}

void HUD::drawBallInHandChip(sf::RenderWindow& w) const {
    sf::Text a = UI::textLeft("BALL IN HAND", true, 13, UI::Palette::good(), 0.f, METER_CY);
    sf::Text b = UI::textLeft("Klik di meja untuk menaruh bola putih", false, 13,
                              UI::Palette::textMuted(), 0.f, METER_CY);
    float wa = a.getLocalBounds().width;
    float wb = b.getLocalBounds().width;
    float total = wa + 14.f + wb;
    float chipW = total + 44.f;
    float chipH = 34.f;
    float x = (1280.f - chipW) / 2.f;

    sf::ConvexShape chip = UI::roundedRect(x, METER_CY - chipH / 2.f, chipW, chipH, 17.f,
                                           sf::Color(13, 28, 34, 240));
    chip.setOutlineThickness(1.5f);
    chip.setOutlineColor(sf::Color(74, 214, 140, 150));
    w.draw(chip);

    float tx = x + 22.f;
    a.setPosition(tx, a.getPosition().y);
    b.setPosition(tx + wa + 14.f, b.getPosition().y);
    w.draw(a);
    w.draw(b);
}

void HUD::drawToast(sf::RenderWindow& w) const {
    if (messageTimer <= 0.f) return;

    float alpha = 1.f;
    if (messageTimer < 0.4f) alpha = messageTimer / 0.4f;

    bool hasTag = !messageTag.empty();
    sf::Text body = UI::textLeft(message, false, 15, withAlpha(UI::Palette::textMain(), alpha),
                                 0.f, TOAST_CY);
    float bodyW = body.getLocalBounds().width;

    sf::Text tag;
    float tagW = 0.f;
    float tagBoxW = 0.f;
    if (hasTag) {
        tag = UI::textLeft(messageTag, true, 12, withAlpha(sf::Color(255, 255, 255), alpha),
                           0.f, TOAST_CY);
        tagW = tag.getLocalBounds().width;
        tagBoxW = tagW + 20.f;
    }

    float h = 36.f;
    float contentW = bodyW + (hasTag ? tagBoxW + 12.f : 0.f);
    float boxW = contentW + 36.f;
    float x = (1280.f - boxW) / 2.f;
    float y = TOAST_CY - h / 2.f;

    sf::ConvexShape box = UI::roundedRect(x, y, boxW, h, 18.f, withAlpha(sf::Color(11, 19, 31, 245), alpha));
    box.setOutlineThickness(1.5f);
    box.setOutlineColor(withAlpha(hasTag ? UI::Palette::danger() : UI::Palette::gold(), alpha * 0.8f));
    w.draw(box);

    float cx = x + 18.f;
    if (hasTag) {
        sf::ConvexShape pill = UI::roundedRect(cx, TOAST_CY - 10.f, tagBoxW, 20.f, 10.f,
                                               withAlpha(UI::Palette::danger(), alpha));
        w.draw(pill);
        tag.setPosition(cx + 10.f, tag.getPosition().y);
        w.draw(tag);
        cx += tagBoxW + 12.f;
    }
    body.setPosition(cx, body.getPosition().y);
    w.draw(body);
}

void HUD::draw(sf::RenderWindow& w) {
    drawPlayerCard(w, 0);
    drawPlayerCard(w, 1);
    drawTargetBadge(w);

    if (ballInHand) drawBallInHandChip(w);
    else            drawPowerMeter(w);

    drawToast(w);
}
