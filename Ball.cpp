#include "Ball.h"
#include "VectorMath.h"

const sf::Font* Ball::numberFont = 0;

Ball::Ball(int number, const sf::Vector2f& pos, float radius, const sf::Color& color)
    : number(number), position(pos), velocity(0.f, 0.f),
      radius(radius), color(color), shape(radius), pocketed(false) {
    shape.setFillColor(number == 9 ? sf::Color(250, 250, 245) : color);
    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(sf::Color(35, 35, 35));
    shape.setOrigin(radius, radius);
    shape.setPosition(position);
}

void Ball::move(float dt) {
    position += velocity * dt;
    shape.setPosition(position);
}

void Ball::setVelocity(const sf::Vector2f& v) {
    velocity = v;
}

const sf::Vector2f& Ball::getVelocity() const {
    return velocity;
}

bool Ball::isMoving(float threshold) const {
    return VectorMath::lengthSq(velocity) > threshold * threshold;
}

void Ball::stop() {
    velocity = sf::Vector2f(0.f, 0.f);
}

void Ball::setPocketed(bool p) {
    pocketed = p;
    if (p) stop();
}

bool Ball::isPocketed() const {
    return pocketed;
}

void Ball::resetTo(const sf::Vector2f& pos) {
    position = pos;
    velocity = sf::Vector2f(0.f, 0.f);
    pocketed = false;
    shape.setPosition(position);
}

void Ball::draw(sf::RenderWindow& w) {
    if (pocketed) return;

    sf::CircleShape shadow(radius);
    shadow.setOrigin(radius, radius);
    shadow.setPosition(position.x + 2.f, position.y + 3.f);
    shadow.setFillColor(sf::Color(0, 0, 0, 55));
    w.draw(shadow);

    w.draw(shape);

    if (number == 9) {
        sf::RectangleShape stripe(sf::Vector2f(radius * 1.9f, radius * 0.95f));
        stripe.setOrigin(stripe.getSize().x / 2.f, stripe.getSize().y / 2.f);
        stripe.setPosition(position);
        stripe.setFillColor(color);
        w.draw(stripe);
    }

    if (number > 0) {
        float labelR = radius * 0.52f;
        sf::CircleShape label(labelR);
        label.setOrigin(labelR, labelR);
        label.setPosition(position);
        label.setFillColor(sf::Color(250, 250, 245));
        w.draw(label);

        if (numberFont != 0) {
            sf::Text t(VectorMath::toString(number), *numberFont,
                       (unsigned int)(radius * 0.78f));
            t.setFillColor(sf::Color::Black);
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
            t.setPosition(position);
            w.draw(t);
        }
    }

    float shineR = radius * 0.22f;
    sf::CircleShape shine(shineR);
    shine.setOrigin(shineR, shineR);
    shine.setPosition(position.x - radius * 0.32f, position.y - radius * 0.32f);
    shine.setFillColor(sf::Color(255, 255, 255, 90));
    w.draw(shine);
}

int Ball::getNumber() const {
    return number;
}

const sf::Vector2f& Ball::getPosition() const {
    return position;
}

void Ball::setPosition(const sf::Vector2f& p) {
    position = p;
    shape.setPosition(position);
}

float Ball::getRadius() const {
    return radius;
}

const sf::Color& Ball::getColor() const {
    return color;
}

void Ball::setNumberFont(const sf::Font* font) {
    numberFont = font;
}
