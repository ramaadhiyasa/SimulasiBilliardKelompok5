#ifndef PHYSICS_H
#define PHYSICS_H

#include <vector>
#include "Ball.h"
#include "Table.h"

enum PhysicsEventType { EVENT_BALL_HIT, EVENT_RAIL_HIT };

struct PhysicsEvent {
    PhysicsEventType type;
    float strength;
};

class Physics {
public:
    Physics();

    void updateMotion(std::vector<Ball>& balls, const Table& table, float dt);
    void applyFriction(Ball& b, float dt) const;
    bool checkCollision(const Ball& a, const Ball& b) const;
    bool resolveBallCollision(Ball& a, Ball& b);
    bool resolveWallCollision(Ball& b, WallSide side, const Table& t);
    bool allBallsStopped(const std::vector<Ball>& balls) const;
    void stopSlowBalls(std::vector<Ball>& balls) const;

    void resetShotTracking();
    int getFirstBallHit() const;
    bool hasRailHitAfterContact() const;

    const std::vector<PhysicsEvent>& getEvents() const;
    void clearEvents();

private:
    int computeSubSteps(const std::vector<Ball>& balls, float dt) const;
    void enforceWalls(Ball& b, const Table& table);

    float rollingFriction;
    float linearDrag;
    float restitutionBall;
    float restitutionWall;
    float wallTangentialLoss;
    float stopSpeed;
    int minSubSteps;
    int maxSubSteps;
    int solverIterations;

    int firstBallHit;
    bool railHitAfterContact;
    std::vector<PhysicsEvent> events;
};

#endif
