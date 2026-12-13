#ifndef HUD_H
#define HUD_H

#include <SFML/Graphics.hpp>
#include <string>
#include "Player.h"

class HUD {
public:
    HUD();

    void init();
    void setMinPowerRatio(float r);
    void update(const Player& p1,
                const Player& p2,
                int current,
                float ratio,
                int targetBall,
                int foulsP1,
                int foulsP2,
                bool ballInHand);
    void showMessage(const std::string& text, float seconds, const std::string& tag = "");
    void tick(float dt);
    void draw(sf::RenderWindow& w);

private:
    void drawPlayerCard(sf::RenderWindow& w, int i) const;
    void drawTargetBadge(sf::RenderWindow& w) const;
    void drawPowerMeter(sf::RenderWindow& w) const;
    void drawBallInHandChip(sf::RenderWindow& w) const;
    void drawToast(sf::RenderWindow& w) const;

    static const int POWER_SEGMENTS = 20;

    std::string names[2];
    int scores[2];
    int fouls[2];
    int current;
    float powerRatio;
    float minPowerRatio;
    int targetBall;
    bool ballInHand;

    std::string message;
    std::string messageTag;
    float messageTimer;
    float messageDuration;
};

#endif
