#include "Table.h"
#include "VectorMath.h"

namespace {
Pocket makePocket(float x, float y, float radius) {
    Pocket p;
    p.position = sf::Vector2f(x, y);
    p.radius = radius;
    return p;
}

sf::ConvexShape makeDiamondSight(float x, float y, bool horizontalRail) {
    sf::ConvexShape d(4);
    float rx = horizontalRail ? 3.8f : 5.5f;
    float ry = horizontalRail ? 5.5f : 3.8f;
    d.setPoint(0, sf::Vector2f(0.f, -ry));
    d.setPoint(1, sf::Vector2f(rx, 0.f));
    d.setPoint(2, sf::Vector2f(0.f, ry));
    d.setPoint(3, sf::Vector2f(-rx, 0.f));
    d.setPosition(x, y);
    d.setFillColor(sf::Color(238, 214, 148));
    d.setOutlineThickness(1.f);
    d.setOutlineColor(sf::Color(115, 84, 32));
    return d;
}
}

Table::Table(const sf::Vector2f& size, const sf::Vector2f& origin)
    : cushionWidth(30.f) {
    playfield = sf::FloatRect(origin.x + cushionWidth, origin.y + cushionWidth,
                              size.x - 2.f * cushionWidth, size.y - 2.f * cushionWidth);

    float L = playfield.left;
    float T = playfield.top;
    float R = L + playfield.width;
    float B = T + playfield.height;
    float cx = L + playfield.width / 2.f;
    const float pr = 27.f;

    pockets.push_back(makePocket(L - 4.f, T - 4.f, pr));
    pockets.push_back(makePocket(R + 4.f, T - 4.f, pr));
    pockets.push_back(makePocket(L - 4.f, B + 4.f, pr));
    pockets.push_back(makePocket(R + 4.f, B + 4.f, pr));
    pockets.push_back(makePocket(cx, T - 6.f, pr));
    pockets.push_back(makePocket(cx, B + 6.f, pr));

    headSpot = sf::Vector2f(L + playfield.width * 0.25f, T + playfield.height / 2.f);
    rackSpot = sf::Vector2f(L + playfield.width * 0.70f, T + playfield.height / 2.f);

    initVisuals(size, origin);
}

void Table::initVisuals(const sf::Vector2f& size, const sf::Vector2f& origin) {
    studioBg.setPrimitiveType(sf::Quads);
    studioBg.resize(4);
    studioBg[0] = sf::Vertex(sf::Vector2f(0.f, 0.f), sf::Color(10, 19, 32));
    studioBg[1] = sf::Vertex(sf::Vector2f(1280.f, 0.f), sf::Color(15, 28, 46));
    studioBg[2] = sf::Vertex(sf::Vector2f(1280.f, 720.f), sf::Color(9, 17, 29));
    studioBg[3] = sf::Vertex(sf::Vector2f(0.f, 720.f), sf::Color(14, 25, 42));

    tableShadow.setSize(sf::Vector2f(size.x + 18.f, size.y + 18.f));
    tableShadow.setPosition(origin.x - 5.f, origin.y - 3.f);
    tableShadow.setFillColor(sf::Color(4, 8, 15, 185));

    frameShape.setSize(size);
    frameShape.setPosition(origin);
    frameShape.setFillColor(sf::Color(94, 48, 22));
    frameShape.setOutlineThickness(2.5f);
    frameShape.setOutlineColor(sf::Color(142, 82, 42));

    woodTrimShape.setSize(sf::Vector2f(size.x - 14.f, size.y - 14.f));
    woodTrimShape.setPosition(origin.x + 7.f, origin.y + 7.f);
    woodTrimShape.setFillColor(sf::Color(64, 32, 14));

    const float railInset = 7.f;
    innerRailShape.setSize(sf::Vector2f(playfield.width + 2.f * railInset,
                                        playfield.height + 2.f * railInset));
    innerRailShape.setPosition(playfield.left - railInset, playfield.top - railInset);
    innerRailShape.setFillColor(sf::Color(14, 78, 44));

    feltShape.setSize(sf::Vector2f(playfield.width, playfield.height));
    feltShape.setPosition(playfield.left, playfield.top);
    feltShape.setFillColor(sf::Color(21, 112, 64));

    feltLighting.setPrimitiveType(sf::TriangleFan);
    feltLighting.resize(6);
    sf::Vector2f center(playfield.left + playfield.width * 0.5f,
                        playfield.top + playfield.height * 0.5f);
    feltLighting[0] = sf::Vertex(center, sf::Color(48, 156, 94, 90));
    feltLighting[1] = sf::Vertex(sf::Vector2f(playfield.left, playfield.top), sf::Color(11, 60, 34, 70));
    feltLighting[2] = sf::Vertex(sf::Vector2f(playfield.left + playfield.width, playfield.top), sf::Color(11, 60, 34, 70));
    feltLighting[3] = sf::Vertex(sf::Vector2f(playfield.left + playfield.width, playfield.top + playfield.height), sf::Color(11, 60, 34, 70));
    feltLighting[4] = sf::Vertex(sf::Vector2f(playfield.left, playfield.top + playfield.height), sf::Color(11, 60, 34, 70));
    feltLighting[5] = feltLighting[1];

    headLine.setSize(sf::Vector2f(1.5f, playfield.height));
    headLine.setPosition(headSpot.x, playfield.top);
    headLine.setFillColor(sf::Color(235, 250, 240, 50));

    headSpotDot.setRadius(3.5f);
    headSpotDot.setOrigin(3.5f, 3.5f);
    headSpotDot.setFillColor(sf::Color(240, 250, 242, 95));
    headSpotDot.setPosition(headSpot);

    rackSpotDot.setRadius(3.5f);
    rackSpotDot.setOrigin(3.5f, 3.5f);
    rackSpotDot.setFillColor(sf::Color(240, 250, 242, 95));
    rackSpotDot.setPosition(rackSpot);

    float topRailY = origin.y + 12.f;
    float bottomRailY = origin.y + size.y - 12.f;
    float leftRailX = origin.x + 12.f;
    float rightRailX = origin.x + size.x - 12.f;

    for (int i = 1; i <= 3; ++i) {
        float t = static_cast<float>(i) / 4.f;
        float xLeftHalf = playfield.left + (playfield.width * 0.5f) * t;
        float xRightHalf = playfield.left + playfield.width * 0.5f + (playfield.width * 0.5f) * t;

        diamondSights.push_back(makeDiamondSight(xLeftHalf, topRailY, true));
        diamondSights.push_back(makeDiamondSight(xRightHalf, topRailY, true));
        diamondSights.push_back(makeDiamondSight(xLeftHalf, bottomRailY, true));
        diamondSights.push_back(makeDiamondSight(xRightHalf, bottomRailY, true));
    }

    for (int i = 1; i <= 3; ++i) {
        float t = static_cast<float>(i) / 4.f;
        float yPos = playfield.top + playfield.height * t;
        diamondSights.push_back(makeDiamondSight(leftRailX, yPos, false));
        diamondSights.push_back(makeDiamondSight(rightRailX, yPos, false));
    }

    pocketBrassRings.resize(pockets.size());
    pocketLeatherRims.resize(pockets.size());
    pocketHoles.resize(pockets.size());

    for (size_t i = 0; i < pockets.size(); ++i) {
        float r = pockets[i].radius;

        pocketBrassRings[i].setRadius(r + 5.5f);
        pocketBrassRings[i].setOrigin(r + 5.5f, r + 5.5f);
        pocketBrassRings[i].setPosition(pockets[i].position);
        pocketBrassRings[i].setFillColor(sf::Color(204, 158, 58));
        pocketBrassRings[i].setOutlineThickness(1.5f);
        pocketBrassRings[i].setOutlineColor(sf::Color(126, 92, 26));

        pocketLeatherRims[i].setRadius(r + 2.5f);
        pocketLeatherRims[i].setOrigin(r + 2.5f, r + 2.5f);
        pocketLeatherRims[i].setPosition(pockets[i].position);
        pocketLeatherRims[i].setFillColor(sf::Color(42, 25, 14));

        pocketHoles[i].setRadius(r);
        pocketHoles[i].setOrigin(r, r);
        pocketHoles[i].setPosition(pockets[i].position);
        pocketHoles[i].setFillColor(sf::Color(9, 11, 14));
    }
}

WallSide Table::checkBoundary(const Ball& b) const {
    const sf::Vector2f& p = b.getPosition();
    float r = b.getRadius();
    if (p.x - r < playfield.left) return WALL_LEFT;
    if (p.x + r > playfield.left + playfield.width) return WALL_RIGHT;
    if (p.y - r < playfield.top) return WALL_TOP;
    if (p.y + r > playfield.top + playfield.height) return WALL_BOTTOM;
    return WALL_NONE;
}

int Table::detectPocket(const Ball& b) const {
    for (size_t i = 0; i < pockets.size(); ++i) {
        if (VectorMath::distance(b.getPosition(), pockets[i].position) < pockets[i].radius)
            return (int)i;
    }
    return -1;
}

bool Table::isInPocketMouth(const Ball& b) const {
    for (size_t i = 0; i < pockets.size(); ++i) {
        float mouthRadius = pockets[i].radius + b.getRadius() * 0.35f;
        if (VectorMath::distance(b.getPosition(), pockets[i].position) < mouthRadius)
            return true;
    }
    return false;
}

bool Table::isNearAnyPocket(const sf::Vector2f& pos, float extraRadius) const {
    for (size_t i = 0; i < pockets.size(); ++i) {
        if (VectorMath::distance(pos, pockets[i].position) < pockets[i].radius + extraRadius)
            return true;
    }
    return false;
}

sf::Vector2f Table::clampToPlayfield(const sf::Vector2f& pos, float radius) const {
    float x = VectorMath::clamp(pos.x, playfield.left + radius,
                                playfield.left + playfield.width - radius);
    float y = VectorMath::clamp(pos.y, playfield.top + radius,
                                playfield.top + playfield.height - radius);
    return sf::Vector2f(x, y);
}

const sf::FloatRect& Table::getPlayfield() const {
    return playfield;
}

const std::vector<Pocket>& Table::getPockets() const {
    return pockets;
}

const sf::Vector2f& Table::getHeadSpot() const {
    return headSpot;
}

const sf::Vector2f& Table::getRackSpot() const {
    return rackSpot;
}

void Table::draw(sf::RenderWindow& w) {
    w.draw(studioBg);
    w.draw(tableShadow);
    w.draw(frameShape);
    w.draw(woodTrimShape);
    w.draw(innerRailShape);
    w.draw(feltShape);
    w.draw(feltLighting);
    w.draw(headLine);
    w.draw(headSpotDot);
    w.draw(rackSpotDot);

    for (size_t i = 0; i < diamondSights.size(); ++i) {
        w.draw(diamondSights[i]);
    }
    for (size_t i = 0; i < pockets.size(); ++i) {
        w.draw(pocketBrassRings[i]);
        w.draw(pocketLeatherRims[i]);
        w.draw(pocketHoles[i]);
    }
}
