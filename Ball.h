#ifndef BALL_H
#define BALL_H

#include <SFML/Graphics.hpp>

class Ball {
public:
    Ball(int number = 0,
         const sf::Vector2f& pos = sf::Vector2f(0.f, 0.f),
         float radius = 12.f,
         const sf::Color& color = sf::Color::White);

    void move(float dt);
    void setVelocity(const sf::Vector2f& v);
    const sf::Vector2f& getVelocity() const;
    bool isMoving(float threshold) const;
    void stop();
    void setPocketed(bool p);
    bool isPocketed() const;
    void resetTo(const sf::Vector2f& pos);
    void draw(sf::RenderWindow& w);

    int getNumber() const;
    const sf::Vector2f& getPosition() const;
    void setPosition(const sf::Vector2f& p);
    float getRadius() const;
    const sf::Color& getColor() const;

    static void setNumberFont(const sf::Font* font);

private:
    int number;
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    sf::Color color;
    sf::CircleShape shape;
    bool pocketed;

    static const sf::Font* numberFont;
};

#endif
