#ifndef VECTORMATH_H
#define VECTORMATH_H

#include <SFML/System/Vector2.hpp>
#include <cmath>
#include <sstream>
#include <string>

namespace VectorMath {

const float PI = 3.14159265358979f;

inline float dot(const sf::Vector2f& a, const sf::Vector2f& b) {
    return a.x * b.x + a.y * b.y;
}

inline float lengthSq(const sf::Vector2f& v) {
    return dot(v, v);
}

inline float length(const sf::Vector2f& v) {
    return std::sqrt(lengthSq(v));
}

inline float distance(const sf::Vector2f& a, const sf::Vector2f& b) {
    return length(b - a);
}

inline sf::Vector2f normalize(const sf::Vector2f& v) {
    float len = length(v);
    if (len <= 0.0001f) return sf::Vector2f(0.f, 0.f);
    return sf::Vector2f(v.x / len, v.y / len);
}

inline float clamp(float val, float lo, float hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

inline sf::Vector2f reflect(const sf::Vector2f& v, const sf::Vector2f& normal) {
    return v - normal * (2.f * dot(v, normal));
}

inline std::string toString(int n) {
    std::ostringstream os;
    os << n;
    return os.str();
}

}

#endif
