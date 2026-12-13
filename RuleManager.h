#ifndef RULEMANAGER_H
#define RULEMANAGER_H

#include <string>
#include "Player.h"
#include "Ball.h"

enum ShotResult {
    SHOT_CONTINUE,
    SHOT_NO_POCKET,
    SHOT_FOUL,
    SHOT_GAME_OVER
};

enum FoulType {
    FOUL_NONE,
    FOUL_SCRATCH,
    FOUL_NO_HIT,
    FOUL_WRONG_BALL_FIRST,
    FOUL_NO_RAIL,
    FOUL_THREE_CONSECUTIVE
};

class RuleManager {
public:
    RuleManager();

    void startMatch(Player* p);
    void beginShot();
    void registerFirstHit(int ballNumber);
    void registerRailHitAfterContact();
    void registerPocketed(const Ball& b);
    ShotResult evaluateShot();
    void nextTurn();
    void resetShotData();

    int getLowestBallNumber() const;
    FoulType getLastFoul() const;
    std::string getFoulDescription() const;
    bool needsRespotNineBall() const;
    int getConsecutiveFouls(int playerIndex) const;
    const std::string& getWinReason() const;

    const Player& getCurrentPlayer() const;
    int getCurrentIndex() const;
    bool isGameOver() const;
    const Player& getWinner() const;

private:
    Player* players;
    int currentIndex;
    int winnerIndex;
    int pocketedThisShot;
    int remainingBalls;
    bool ballOnTable[10];
    int targetBallAtShotStart;
    int firstHitBall;
    bool railHitAfterContact;
    bool cueBallPocketed;
    bool nineBallPocketedThisShot;
    bool respotNineBall;
    FoulType lastFoul;
    int consecutiveFouls[2];
    bool gameOver;
    std::string winReason;
};

#endif
