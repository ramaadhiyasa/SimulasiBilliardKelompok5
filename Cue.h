#ifndef CUE_H
#define CUE_H

#include <SFML/Graphics.hpp>
#include <vector>
#include "Ball.h"
#include "Table.h"

class Cue {
public:
    Cue();

    void setTarget(Ball* b);
    void aim(const sf::Vector2f& mousePos);
    void startCharging(const sf::Vector2f& mousePos);
    void updatePull(const sf::Vector2f& mousePos);
    sf::Vector2f shoot();
    void setVisible(bool v);
    void cancel();
    float getPowerRatio() const;
    bool isCharging() const;
    float getAngle() const;
    float getMinPowerRatio() const;
    void setGuideEnabled(bool on);

    void draw(sf::RenderWindow& w,
              const std::vector<Ball>& balls,
              const Table& table,
              int targetBallNumber);

private:
    void drawAimIndicator(sf::RenderWindow& w,
                          const sf::Vector2f& pos,
                          float radius,
                          const sf::Vector2f& dir,
                          const std::vector<Ball>& balls,
                          const Table& table,
                          int targetBallNumber) const;
    void drawDottedLine(sf::RenderWindow& w,
                        const sf::Vector2f& start,
                        const sf::Vector2f& end,
                        const sf::Color& color,
                        float spacing,
                        float dotRadius,
                        float minAlphaRatio) const;
    void drawArrow(sf::RenderWindow& w,
                   const sf::Vector2f& start,
                   const sf::Vector2f& dir,
                   float length,
                   const sf::Color& color) const;
    void drawStick(sf::RenderWindow& w,
                   const sf::Vector2f& pos,
                   float radius,
                   const sf::Vector2f& dir) const;

    float angle;
    float power;
    float minPower;
    float maxPower;
    float pullDistMax;
    sf::Vector2f pullAnchor;
    bool charging;
    bool visible;
    bool guideEnabled;
    Ball* target;
};

#endif
