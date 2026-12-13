#include "Cue.h"
#include "VectorMath.h"
#include <cmath>

namespace {
const float STICK_LENGTH = 330.f;
const float STICK_THICKNESS = 7.5f;
const float MAX_PULL = 90.f;
const float MAX_RAY_DIST = 1400.f;
const float TARGET_ARROW_LEN = 115.f;
const float DEFLECT_LINE_LEN = 85.f;
const float BANK_PREVIEW_LEN = 130.f;
}

Cue::Cue()
    : angle(0.f), power(0.f), minPower(80.f), maxPower(1500.f),
      pullDistMax(180.f), charging(false), visible(false),
      guideEnabled(true), target(0) {
}

void Cue::setTarget(Ball* b) {
    target = b;
}

void Cue::aim(const sf::Vector2f& mousePos) {
    if (target == 0 || charging) return;
    sf::Vector2f d = mousePos - target->getPosition();
    if (VectorMath::lengthSq(d) < 1.f) return;
    angle = std::atan2(d.y, d.x);
}

void Cue::startCharging(const sf::Vector2f& mousePos) {
    if (!visible || charging) return;
    charging = true;
    power = 0.f;
    pullAnchor = mousePos;
}

void Cue::updatePull(const sf::Vector2f& mousePos) {
    if (!charging) return;
    sf::Vector2f back(-std::cos(angle), -std::sin(angle));
    float pulled = VectorMath::dot(mousePos - pullAnchor, back);
    if (pulled < 0.f) pulled = 0.f;
    if (pulled > pullDistMax) pulled = pullDistMax;
    power = pulled / pullDistMax * maxPower;
}

sf::Vector2f Cue::shoot() {
    if (!charging) return sf::Vector2f(0.f, 0.f);

    float p = power;
    charging = false;
    power = 0.f;

    if (p < minPower) return sf::Vector2f(0.f, 0.f);
    return sf::Vector2f(std::cos(angle), std::sin(angle)) * p;
}

void Cue::setVisible(bool v) {
    visible = v;
    if (!v) cancel();
}

void Cue::cancel() {
    charging = false;
    power = 0.f;
}

float Cue::getPowerRatio() const {
    if (maxPower <= 0.f) return 0.f;
    return power / maxPower;
}

bool Cue::isCharging() const {
    return charging;
}

float Cue::getAngle() const {
    return angle;
}

float Cue::getMinPowerRatio() const {
    if (maxPower <= 0.f) return 0.f;
    return minPower / maxPower;
}

void Cue::setGuideEnabled(bool on) {
    guideEnabled = on;
}

void Cue::drawDottedLine(sf::RenderWindow& w,
                         const sf::Vector2f& start,
                         const sf::Vector2f& end,
                         const sf::Color& color,
                         float spacing,
                         float dotRadius,
                         float minAlphaRatio) const {
    sf::Vector2f diff = end - start;
    float totalLen = VectorMath::length(diff);
    if (totalLen <= 1.f) return;

    sf::Vector2f stepDir = diff / totalLen;

    sf::Vertex coreLine[2];
    coreLine[0] = sf::Vertex(start, sf::Color(color.r, color.g, color.b, (sf::Uint8)(color.a * 0.35f)));
    coreLine[1] = sf::Vertex(end, sf::Color(color.r, color.g, color.b, (sf::Uint8)(color.a * 0.12f)));
    w.draw(coreLine, 2, sf::Lines);

    for (float d = spacing * 0.5f; d < totalLen; d += spacing) {
        float t = d / totalLen;
        float alphaScale = 1.f - t * (1.f - minAlphaRatio);
        sf::Vector2f p = start + stepDir * d;

        sf::CircleShape glow(dotRadius * 1.9f);
        glow.setOrigin(dotRadius * 1.9f, dotRadius * 1.9f);
        glow.setPosition(p);
        glow.setFillColor(sf::Color(color.r, color.g, color.b,
                                    (sf::Uint8)(color.a * alphaScale * 0.25f)));
        w.draw(glow);

        sf::CircleShape dot(dotRadius);
        dot.setOrigin(dotRadius, dotRadius);
        dot.setPosition(p);
        dot.setFillColor(sf::Color(color.r, color.g, color.b,
                                   (sf::Uint8)(color.a * alphaScale)));
        w.draw(dot);
    }
}

void Cue::drawArrow(sf::RenderWindow& w,
                    const sf::Vector2f& start,
                    const sf::Vector2f& dir,
                    float length,
                    const sf::Color& color) const {
    if (length <= 8.f) return;

    sf::Vector2f end = start + dir * length;
    sf::Vector2f perp(-dir.y, dir.x);

    float halfW = 2.0f;
    sf::Vector2f shaftEnd = end - dir * 10.f;
    sf::Vertex shaft[4];
    shaft[0] = sf::Vertex(start + perp * halfW, color);
    shaft[1] = sf::Vertex(start - perp * halfW, color);
    shaft[2] = sf::Vertex(shaftEnd - perp * halfW, sf::Color(color.r, color.g, color.b, 200));
    shaft[3] = sf::Vertex(shaftEnd + perp * halfW, sf::Color(color.r, color.g, color.b, 200));
    w.draw(shaft, 4, sf::Quads);

    sf::ConvexShape head(3);
    head.setPoint(0, end);
    head.setPoint(1, shaftEnd + perp * 6.5f);
    head.setPoint(2, shaftEnd - perp * 6.5f);
    head.setFillColor(color);
    w.draw(head);
}

void Cue::drawAimIndicator(sf::RenderWindow& w,
                           const sf::Vector2f& pos,
                           float radius,
                           const sf::Vector2f& dir,
                           const std::vector<Ball>& balls,
                           const Table& table,
                           int targetBallNumber) const {
    const sf::FloatRect& pf = table.getPlayfield();

    float minX = pf.left + radius;
    float maxX = pf.left + pf.width - radius;
    float minY = pf.top + radius;
    float maxY = pf.top + pf.height - radius;

    float bestT = MAX_RAY_DIST;
    sf::Vector2f wallNormal(0.f, 0.f);

    if (dir.x < -0.0001f) {
        float t = (minX - pos.x) / dir.x;
        if (t > 0.f && t < bestT) { bestT = t; wallNormal = sf::Vector2f(1.f, 0.f); }
    } else if (dir.x > 0.0001f) {
        float t = (maxX - pos.x) / dir.x;
        if (t > 0.f && t < bestT) { bestT = t; wallNormal = sf::Vector2f(-1.f, 0.f); }
    }

    if (dir.y < -0.0001f) {
        float t = (minY - pos.y) / dir.y;
        if (t > 0.f && t < bestT) { bestT = t; wallNormal = sf::Vector2f(0.f, 1.f); }
    } else if (dir.y > 0.0001f) {
        float t = (maxY - pos.y) / dir.y;
        if (t > 0.f && t < bestT) { bestT = t; wallNormal = sf::Vector2f(0.f, -1.f); }
    }

    int hitBallIdx = -1;
    for (size_t i = 0; i < balls.size(); ++i) {
        if (balls[i].isPocketed() || balls[i].getNumber() == 0) continue;

        sf::Vector2f oc = pos - balls[i].getPosition();
        float sumR = radius + balls[i].getRadius();
        float b = VectorMath::dot(oc, dir);
        float c = VectorMath::dot(oc, oc) - sumR * sumR;
        float disc = b * b - c;

        if (disc >= 0.f) {
            float t = -b - std::sqrt(disc);
            if (t >= 0.f && t < bestT) {
                bestT = t;
                hitBallIdx = (int)i;
            }
        }
    }

    sf::Vector2f impactPos = pos + dir * bestT;

    sf::Color aimColor(255, 245, 200, 210);
    bool isLegalTarget = false;
    if (hitBallIdx != -1) {
        isLegalTarget = (balls[hitBallIdx].getNumber() == targetBallNumber);
        if (isLegalTarget) {
            aimColor = sf::Color(80, 245, 190, 225);
        } else {
            aimColor = sf::Color(255, 95, 85, 225);
        }
    }

    sf::CircleShape cueRing(radius + 4.f);
    cueRing.setOrigin(radius + 4.f, radius + 4.f);
    cueRing.setPosition(pos);
    cueRing.setFillColor(sf::Color::Transparent);
    cueRing.setOutlineThickness(1.5f);
    cueRing.setOutlineColor(sf::Color(aimColor.r, aimColor.g, aimColor.b, 130));
    w.draw(cueRing);

    sf::Vector2f lineStart = pos + dir * (radius + 3.f);
    if (bestT > radius + 4.f) {
        drawDottedLine(w, lineStart, impactPos, aimColor, 14.f, 2.3f, 0.45f);
    }

    sf::CircleShape ghost(radius);
    ghost.setOrigin(radius, radius);
    ghost.setPosition(impactPos);
    ghost.setFillColor(sf::Color(aimColor.r, aimColor.g, aimColor.b, 40));
    ghost.setOutlineThickness(1.8f);
    ghost.setOutlineColor(sf::Color(aimColor.r, aimColor.g, aimColor.b, 200));
    w.draw(ghost);

    sf::CircleShape ghostCenter(2.2f);
    ghostCenter.setOrigin(2.2f, 2.2f);
    ghostCenter.setPosition(impactPos);
    ghostCenter.setFillColor(sf::Color(255, 255, 255, 220));
    w.draw(ghostCenter);

    if (hitBallIdx != -1) {
        const Ball& hitBall = balls[hitBallIdx];
        sf::Vector2f objDir = VectorMath::normalize(hitBall.getPosition() - impactPos);

        sf::CircleShape targetHalo(hitBall.getRadius() + 4.5f);
        targetHalo.setOrigin(hitBall.getRadius() + 4.5f, hitBall.getRadius() + 4.5f);
        targetHalo.setPosition(hitBall.getPosition());
        targetHalo.setFillColor(sf::Color::Transparent);
        targetHalo.setOutlineThickness(2.2f);
        targetHalo.setOutlineColor(aimColor);
        w.draw(targetHalo);

        float alignment = VectorMath::clamp(VectorMath::dot(dir, objDir), 0.f, 1.f);
        float arrowLen = 45.f + TARGET_ARROW_LEN * alignment;
        drawArrow(w, hitBall.getPosition() + objDir * (hitBall.getRadius() + 3.f),
                  objDir, arrowLen, aimColor);

        sf::Vector2f tangent = dir - objDir * VectorMath::dot(dir, objDir);
        float tanMag = VectorMath::length(tangent);
        if (tanMag > 0.08f) {
            sf::Vector2f tanDir = tangent / tanMag;
            float defLen = DEFLECT_LINE_LEN * tanMag;
            drawDottedLine(w, impactPos, impactPos + tanDir * defLen,
                           sf::Color(255, 255, 255, 160), 10.f, 1.7f, 0.2f);
        }
    } else if (VectorMath::lengthSq(wallNormal) > 0.5f) {
        sf::Vector2f bounceDir = VectorMath::reflect(dir, wallNormal);
        drawDottedLine(w, impactPos, impactPos + bounceDir * BANK_PREVIEW_LEN,
                       sf::Color(255, 235, 165, 155), 13.f, 1.9f, 0.15f);
    }
}

void Cue::drawStick(sf::RenderWindow& w,
                    const sf::Vector2f& pos,
                    float radius,
                    const sf::Vector2f& dir) const {
    float pull = getPowerRatio() * MAX_PULL;
    float deg = angle * 180.f / VectorMath::PI;
    sf::Vector2f tipPos = pos - dir * (radius + 5.f + pull);

    sf::RectangleShape shaft(sf::Vector2f(STICK_LENGTH, STICK_THICKNESS));
    shaft.setOrigin(STICK_LENGTH, STICK_THICKNESS / 2.f);
    shaft.setPosition(tipPos);
    shaft.setRotation(deg);
    shaft.setFillColor(sf::Color(225, 190, 140));
    shaft.setOutlineThickness(1.f);
    shaft.setOutlineColor(sf::Color(90, 62, 32));
    w.draw(shaft);

    float buttLen = STICK_LENGTH * 0.42f;
    sf::RectangleShape butt(sf::Vector2f(buttLen, STICK_THICKNESS + 1.2f));
    butt.setOrigin(STICK_LENGTH, (STICK_THICKNESS + 1.2f) / 2.f);
    butt.setPosition(tipPos);
    butt.setRotation(deg);
    butt.setFillColor(sf::Color(48, 32, 24));
    w.draw(butt);

    sf::RectangleShape ferrule(sf::Vector2f(12.f, STICK_THICKNESS));
    ferrule.setOrigin(12.f, STICK_THICKNESS / 2.f);
    ferrule.setPosition(tipPos);
    ferrule.setRotation(deg);
    ferrule.setFillColor(sf::Color(245, 245, 240));
    w.draw(ferrule);

    sf::RectangleShape tip(sf::Vector2f(4.5f, STICK_THICKNESS));
    tip.setOrigin(4.5f, STICK_THICKNESS / 2.f);
    tip.setPosition(tipPos);
    tip.setRotation(deg);
    tip.setFillColor(sf::Color(55, 130, 215));
    w.draw(tip);
}

void Cue::draw(sf::RenderWindow& w,
               const std::vector<Ball>& balls,
               const Table& table,
               int targetBallNumber) {
    if (!visible || target == 0) return;

    sf::Vector2f pos = target->getPosition();
    float r = target->getRadius();
    sf::Vector2f dir(std::cos(angle), std::sin(angle));

    if (guideEnabled)
        drawAimIndicator(w, pos, r, dir, balls, table, targetBallNumber);
    drawStick(w, pos, r, dir);
}
