#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <vector>
#include "Ball.h"
#include "Player.h"
#include "Table.h"
#include "Cue.h"
#include "Physics.h"
#include "RuleManager.h"
#include "GameMenu.h"
#include "HUD.h"
#include "Settings.h"
#include "Audio.h"

enum GameState {
    STATE_MAIN_MENU,
    STATE_AIMING,
    STATE_BALL_IN_HAND,
    STATE_BALLS_MOVING,
    STATE_PAUSED,
    STATE_GAME_OVER
};

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(float dt);
    void render();

    void startGame();
    void setupBalls();
    void fireShot();
    void checkPockets();
    void handleShotFinished();
    void placeCueBall();
    void respotNineBall();
    bool isValidCueBallPosition(const sf::Vector2f& pos) const;
    void drawBallInHandPreview();
    void changeState(GameState s);
    void endGame();
    void pauseGame();
    void resumeGame();
    void handleMenuAction(MenuAction a);
    void applySettings();
    void playPhysicsSounds();

    GameState state;
    GameState stateBeforePause;
    sf::RenderWindow window;
    Settings settings;
    AudioManager audio;
    std::vector<Ball> balls;
    Player players[2];
    Table table;
    Cue cue;
    Physics physics;
    RuleManager rules;
    GameMenu menu;
    HUD hud;
    sf::Vector2f ballInHandPos;
    bool ballInHandValid;
};

#endif
