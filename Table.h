#ifndef TABLE_H
#define TABLE_H

#include <SFML/Graphics.hpp>
#include <vector>
#include "Ball.h"

struct Pocket {
    sf::Vector2f position;
    float radius;
};

enum WallSide { WALL_NONE, WALL_LEFT, WALL_RIGHT, WALL_TOP, WALL_BOTTOM };

class Table {
public:
    Table(const sf::Vector2f& size = sf::Vector2f(1100.f, 520.f),
          const sf::Vector2f& origin = sf::Vector2f(90.f, 100.f));

    WallSide checkBoundary(const Ball& b) const;
    int detectPocket(const Ball& b) const;
    bool isInPocketMouth(const Ball& b) const;
    bool isNearAnyPocket(const sf::Vector2f& pos, float extraRadius) const;
    sf::Vector2f clampToPlayfield(const sf::Vector2f& pos, float radius) const;

    const sf::FloatRect& getPlayfield() const;
    const std::vector<Pocket>& getPockets() const;
    const sf::Vector2f& getHeadSpot() const;
    const sf::Vector2f& getRackSpot() const;
    void draw(sf::RenderWindow& w);

private:
    void initVisuals(const sf::Vector2f& size, const sf::Vector2f& origin);

    sf::FloatRect playfield;
    float cushionWidth;
    std::vector<Pocket> pockets;
    sf::Vector2f headSpot;
    sf::Vector2f rackSpot;

    sf::VertexArray studioBg;
    sf::RectangleShape tableShadow;
    sf::RectangleShape frameShape;
    sf::RectangleShape woodTrimShape;
    sf::RectangleShape innerRailShape;
    sf::RectangleShape feltShape;
    sf::VertexArray feltLighting;
    sf::RectangleShape headLine;
    sf::CircleShape headSpotDot;
    sf::CircleShape rackSpotDot;

    std::vector<sf::ConvexShape> diamondSights;
    std::vector<sf::CircleShape> pocketBrassRings;
    std::vector<sf::CircleShape> pocketLeatherRims;
    std::vector<sf::CircleShape> pocketHoles;
};

#endif
