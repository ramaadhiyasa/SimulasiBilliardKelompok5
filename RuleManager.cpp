#include "RuleManager.h"
#include "VectorMath.h"

namespace {
const int TOTAL_NUMBERED_BALLS = 9;
const int MAX_CONSECUTIVE_FOULS = 3;
}

RuleManager::RuleManager()
    : players(0), currentIndex(0), winnerIndex(-1), pocketedThisShot(0),
      remainingBalls(TOTAL_NUMBERED_BALLS), targetBallAtShotStart(1),
      firstHitBall(-1), railHitAfterContact(false), cueBallPocketed(false),
      nineBallPocketedThisShot(false), respotNineBall(false),
      lastFoul(FOUL_NONE), gameOver(false) {
    for (int i = 0; i < 10; ++i) ballOnTable[i] = (i >= 1 && i <= 9);
    consecutiveFouls[0] = 0;
    consecutiveFouls[1] = 0;
}

void RuleManager::startMatch(Player* p) {
    players = p;
    currentIndex = 0;
    winnerIndex = -1;
    pocketedThisShot = 0;
    remainingBalls = TOTAL_NUMBERED_BALLS;
    for (int i = 0; i < 10; ++i) ballOnTable[i] = (i >= 1 && i <= 9);
    targetBallAtShotStart = 1;
    firstHitBall = -1;
    railHitAfterContact = false;
    cueBallPocketed = false;
    nineBallPocketedThisShot = false;
    respotNineBall = false;
    lastFoul = FOUL_NONE;
    consecutiveFouls[0] = 0;
    consecutiveFouls[1] = 0;
    gameOver = false;
    winReason.clear();
}

void RuleManager::beginShot() {
    resetShotData();
    targetBallAtShotStart = getLowestBallNumber();
}

void RuleManager::registerFirstHit(int ballNumber) {
    if (firstHitBall == -1 && ballNumber >= 1 && ballNumber <= 9) {
        firstHitBall = ballNumber;
    }
}

void RuleManager::registerRailHitAfterContact() {
    railHitAfterContact = true;
}

void RuleManager::registerPocketed(const Ball& b) {
    int num = b.getNumber();
    if (num == 0) {
        cueBallPocketed = true;
    } else if (num >= 1 && num <= 9 && ballOnTable[num]) {
        ballOnTable[num] = false;
        ++pocketedThisShot;
        --remainingBalls;
        if (num == 9) nineBallPocketedThisShot = true;
    }
}

ShotResult RuleManager::evaluateShot() {
    lastFoul = FOUL_NONE;
    respotNineBall = false;

    if (cueBallPocketed) {
        lastFoul = FOUL_SCRATCH;
    } else if (firstHitBall == -1) {
        lastFoul = FOUL_NO_HIT;
    } else if (firstHitBall != targetBallAtShotStart) {
        lastFoul = FOUL_WRONG_BALL_FIRST;
    } else if (pocketedThisShot == 0 && !railHitAfterContact) {
        lastFoul = FOUL_NO_RAIL;
    }

    if (lastFoul != FOUL_NONE) {
        ++consecutiveFouls[currentIndex];

        if (nineBallPocketedThisShot) {
            respotNineBall = true;
            ballOnTable[9] = true;
            ++remainingBalls;
        }

        if (consecutiveFouls[currentIndex] >= MAX_CONSECUTIVE_FOULS) {
            lastFoul = FOUL_THREE_CONSECUTIVE;
            gameOver = true;
            winnerIndex = 1 - currentIndex;
            winReason = players[currentIndex].getName() + " melakukan 3 foul berturut-turut";
            return SHOT_GAME_OVER;
        }

        return SHOT_FOUL;
    }

    consecutiveFouls[currentIndex] = 0;

    if (pocketedThisShot > 0) {
        players[currentIndex].addScore(pocketedThisShot);
    }

    if (nineBallPocketedThisShot || remainingBalls <= 0) {
        gameOver = true;
        winnerIndex = currentIndex;
        winReason = players[currentIndex].getName() + " memasukkan Bola 9 secara sah";
        return SHOT_GAME_OVER;
    }

    if (pocketedThisShot > 0) return SHOT_CONTINUE;
    return SHOT_NO_POCKET;
}

void RuleManager::nextTurn() {
    currentIndex = 1 - currentIndex;
}

void RuleManager::resetShotData() {
    pocketedThisShot = 0;
    firstHitBall = -1;
    railHitAfterContact = false;
    cueBallPocketed = false;
    nineBallPocketedThisShot = false;
    respotNineBall = false;
}

int RuleManager::getLowestBallNumber() const {
    for (int i = 1; i <= TOTAL_NUMBERED_BALLS; ++i) {
        if (ballOnTable[i]) return i;
    }
    return 9;
}

FoulType RuleManager::getLastFoul() const {
    return lastFoul;
}

std::string RuleManager::getFoulDescription() const {
    switch (lastFoul) {
        case FOUL_SCRATCH:
            return "Bola putih masuk";
        case FOUL_NO_HIT:
            return "Tidak kena bola";
        case FOUL_WRONG_BALL_FIRST:
            return "Harus kena Bola " +
                   VectorMath::toString(targetBallAtShotStart) + " dulu";
        case FOUL_NO_RAIL:
            return "Tak ada bola kena dinding";
        case FOUL_THREE_CONSECUTIVE:
            return "3 foul beruntun, kalah";
        default:
            return "";
    }
}

bool RuleManager::needsRespotNineBall() const {
    return respotNineBall;
}

int RuleManager::getConsecutiveFouls(int playerIndex) const {
    if (playerIndex < 0 || playerIndex > 1) return 0;
    return consecutiveFouls[playerIndex];
}

const std::string& RuleManager::getWinReason() const {
    return winReason;
}

const Player& RuleManager::getCurrentPlayer() const {
    return players[currentIndex];
}

int RuleManager::getCurrentIndex() const {
    return currentIndex;
}

bool RuleManager::isGameOver() const {
    return gameOver;
}

const Player& RuleManager::getWinner() const {
    return players[winnerIndex < 0 ? 0 : winnerIndex];
}
