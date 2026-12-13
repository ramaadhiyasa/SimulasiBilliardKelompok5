#include "Player.h"

Player::Player(int id, const std::string& name)
    : id(id), name(name), score(0) {
}

void Player::addScore(int points) {
    score += points;
}

void Player::resetScore() {
    score = 0;
}

int Player::getScore() const {
    return score;
}

const std::string& Player::getName() const {
    return name;
}

int Player::getId() const {
    return id;
}
