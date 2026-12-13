#include "Physics.h"
#include "VectorMath.h"
#include <cmath>

Physics::Physics()
    : rollingFriction(240.f),
      linearDrag(0.35f),
      restitutionBall(0.96f),
      restitutionWall(0.82f),
      wallTangentialLoss(0.98f),
      stopSpeed(5.f),
      minSubSteps(4),
      maxSubSteps(16),
      solverIterations(3),
      firstBallHit(-1),
      railHitAfterContact(false) {
}

void Physics::resetShotTracking() {
    firstBallHit = -1;
    railHitAfterContact = false;
}

const std::vector<PhysicsEvent>& Physics::getEvents() const {
    return events;
}

void Physics::clearEvents() {
    events.clear();
}

int Physics::getFirstBallHit() const {
    return firstBallHit;
}

bool Physics::hasRailHitAfterContact() const {
    return railHitAfterContact;
}

int Physics::computeSubSteps(const std::vector<Ball>& balls, float dt) const {
    float maxSpeed = 0.f;
    float minRadius = 12.f;

    for (size_t i = 0; i < balls.size(); ++i) {
        if (balls[i].isPocketed()) continue;
        float sp = VectorMath::length(balls[i].getVelocity());
        if (sp > maxSpeed) maxSpeed = sp;
        if (balls[i].getRadius() < minRadius) minRadius = balls[i].getRadius();
    }

    float maxStepDist = minRadius * 0.4f;
    int needed = (maxStepDist > 0.001f) ? (int)std::ceil((maxSpeed * dt) / maxStepDist) : minSubSteps;

    if (needed < minSubSteps) needed = minSubSteps;
    if (needed > maxSubSteps) needed = maxSubSteps;
    return needed;
}

void Physics::enforceWalls(Ball& b, const Table& table) {
    if (table.isInPocketMouth(b)) return;

    for (int k = 0; k < 2; ++k) {
        WallSide side = table.checkBoundary(b);
        if (side == WALL_NONE) break;
        resolveWallCollision(b, side, table);
    }
}

void Physics::updateMotion(std::vector<Ball>& balls, const Table& table, float dt) {
    if (dt <= 0.f) return;

    int steps = computeSubSteps(balls, dt);
    float h = dt / (float)steps;

    for (int s = 0; s < steps; ++s) {
        for (size_t i = 0; i < balls.size(); ++i) {
            Ball& b = balls[i];
            if (b.isPocketed()) continue;

            b.move(h);
            applyFriction(b, h);
            enforceWalls(b, table);
        }

        for (int iter = 0; iter < solverIterations; ++iter) {
            bool anyCollision = false;
            for (size_t i = 0; i < balls.size(); ++i) {
                if (balls[i].isPocketed()) continue;
                for (size_t j = i + 1; j < balls.size(); ++j) {
                    if (balls[j].isPocketed()) continue;
                    if (checkCollision(balls[i], balls[j])) {
                        if (resolveBallCollision(balls[i], balls[j]))
                            anyCollision = true;
                    }
                }
            }

            for (size_t i = 0; i < balls.size(); ++i) {
                if (!balls[i].isPocketed())
                    enforceWalls(balls[i], table);
            }

            if (!anyCollision) break;
        }
    }
}

void Physics::applyFriction(Ball& b, float dt) const {
    float speed = VectorMath::length(b.getVelocity());
    if (speed <= 0.f) return;

    float decel = rollingFriction + linearDrag * speed;
    float newSpeed = speed - decel * dt;

    if (newSpeed <= stopSpeed) {
        b.stop();
    } else {
        b.setVelocity(b.getVelocity() * (newSpeed / speed));
    }
}

bool Physics::checkCollision(const Ball& a, const Ball& b) const {
    float rr = a.getRadius() + b.getRadius();
    return VectorMath::lengthSq(b.getPosition() - a.getPosition()) < rr * rr;
}

bool Physics::resolveBallCollision(Ball& a, Ball& b) {
    sf::Vector2f d = b.getPosition() - a.getPosition();
    float distSq = VectorMath::lengthSq(d);
    float minDist = a.getRadius() + b.getRadius();

    if (distSq >= minDist * minDist) return false;

    if (firstBallHit == -1) {
        if (a.getNumber() == 0 && b.getNumber() > 0)
            firstBallHit = b.getNumber();
        else if (b.getNumber() == 0 && a.getNumber() > 0)
            firstBallHit = a.getNumber();
    }

    float dist = std::sqrt(distSq);
    sf::Vector2f n(1.f, 0.f);
    if (dist > 0.0001f) {
        n = d / dist;
    } else {
        dist = 0.f;
    }

    float overlap = minDist - dist;
    if (overlap > 0.001f) {
        sf::Vector2f correction = n * (overlap * 0.505f);
        a.setPosition(a.getPosition() - correction);
        b.setPosition(b.getPosition() + correction);
    }

    sf::Vector2f relVel = a.getVelocity() - b.getVelocity();
    float vn = VectorMath::dot(relVel, n);
    if (vn <= 0.f) return true;

    PhysicsEvent ev;
    ev.type = EVENT_BALL_HIT;
    ev.strength = vn;
    if (events.size() < 64) events.push_back(ev);

    float j = (1.f + restitutionBall) * vn * 0.5f;
    a.setVelocity(a.getVelocity() - n * j);
    b.setVelocity(b.getVelocity() + n * j);
    return true;
}

bool Physics::resolveWallCollision(Ball& b, WallSide side, const Table& t) {
    const sf::FloatRect& pf = t.getPlayfield();
    sf::Vector2f p = b.getPosition();
    sf::Vector2f v = b.getVelocity();
    float r = b.getRadius();
    bool bounced = false;
    float impact = 0.f;

    switch (side) {
        case WALL_LEFT:
            p.x = pf.left + r;
            if (v.x < 0.f) {
                impact = -v.x;
                v.x = -v.x * restitutionWall;
                v.y *= wallTangentialLoss;
                bounced = true;
            }
            break;
        case WALL_RIGHT:
            p.x = pf.left + pf.width - r;
            if (v.x > 0.f) {
                impact = v.x;
                v.x = -v.x * restitutionWall;
                v.y *= wallTangentialLoss;
                bounced = true;
            }
            break;
        case WALL_TOP:
            p.y = pf.top + r;
            if (v.y < 0.f) {
                impact = -v.y;
                v.y = -v.y * restitutionWall;
                v.x *= wallTangentialLoss;
                bounced = true;
            }
            break;
        case WALL_BOTTOM:
            p.y = pf.top + pf.height - r;
            if (v.y > 0.f) {
                impact = v.y;
                v.y = -v.y * restitutionWall;
                v.x *= wallTangentialLoss;
                bounced = true;
            }
            break;
        default:
            break;
    }

    b.setPosition(p);
    b.setVelocity(v);

    if (bounced) {
        PhysicsEvent ev;
        ev.type = EVENT_RAIL_HIT;
        ev.strength = impact;
        if (events.size() < 64) events.push_back(ev);
    }

    if (bounced && firstBallHit != -1) {
        railHitAfterContact = true;
    }

    return bounced;
}

bool Physics::allBallsStopped(const std::vector<Ball>& balls) const {
    for (size_t i = 0; i < balls.size(); ++i) {
        if (!balls[i].isPocketed() && balls[i].isMoving(stopSpeed))
            return false;
    }
    return true;
}

void Physics::stopSlowBalls(std::vector<Ball>& balls) const {
    for (size_t i = 0; i < balls.size(); ++i) {
        if (!balls[i].isPocketed() && !balls[i].isMoving(stopSpeed))
            balls[i].stop();
    }
}
