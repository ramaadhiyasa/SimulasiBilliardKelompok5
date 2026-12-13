#include "Game.h"
#include "VectorMath.h"
#include "UI.h"
#include <cstdlib>
#include <ctime>

namespace {

const float BALL_RADIUS = 12.f;
const int PHYSICS_SLICES = 4;

sf::Color tableBg() { return sf::Color(18, 38, 58); }

}

namespace {
sf::ContextSettings makeContext() {
    sf::ContextSettings cs;
    cs.antialiasingLevel = 4;
    return cs;
}
}

Game::Game()
    : state(STATE_MAIN_MENU), stateBeforePause(STATE_AIMING),
      window(sf::VideoMode(1280, 720), "SimulasiBilliard - 9 Ball",
             sf::Style::Titlebar | sf::Style::Close, makeContext()),
      menu(settings),
      ballInHandPos(0.f, 0.f), ballInHandValid(false) {
    std::srand((unsigned)std::time(0));
    window.setFramerateLimit(60);
    Ball::setNumberFont(&UI::bold());
    hud.init();
    hud.setMinPowerRatio(cue.getMinPowerRatio());
    audio.loadAll();
    applySettings();
    menu.setMode(MENU_MAIN);
}

void Game::applySettings() {
    audio.setVolume(settings.volume);
    cue.setGuideEnabled(settings.aimGuide);
}

void Game::playPhysicsSounds() {
    const std::vector<PhysicsEvent>& ev = physics.getEvents();
    for (size_t i = 0; i < ev.size(); ++i) {
        if (ev[i].strength < 25.f) continue;
        float gain = VectorMath::clamp(ev[i].strength / 900.f, 0.15f, 1.f);
        audio.play(ev[i].type == EVENT_BALL_HIT ? SND_BALL : SND_RAIL, gain);
    }
    physics.clearEvents();
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;

        processEvents();
        update(dt);
        render();
    }
}

void Game::processEvents() {
    sf::Event e;
    while (window.pollEvent(e)) {
        if (e.type == sf::Event::Closed) {
            window.close();
            continue;
        }

        switch (state) {
            case STATE_MAIN_MENU:
            case STATE_GAME_OVER:
                handleMenuAction(menu.handleInput(e));
                break;

            case STATE_PAUSED:
                if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape &&
                    !menu.isSubScreen())
                    resumeGame();
                else
                    handleMenuAction(menu.handleInput(e));
                break;

            case STATE_AIMING:
                if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
                    pauseGame();
                } else if (e.type == sf::Event::MouseButtonPressed &&
                           e.mouseButton.button == sf::Mouse::Right) {
                    if (cue.isCharging()) {
                        cue.cancel();
                        hud.showMessage("Dibatalkan", 1.0f);
                    }
                } else if (e.type == sf::Event::MouseButtonPressed &&
                           e.mouseButton.button == sf::Mouse::Left) {
                    cue.startCharging(window.mapPixelToCoords(
                        sf::Vector2i(e.mouseButton.x, e.mouseButton.y)));
                } else if (e.type == sf::Event::MouseButtonReleased &&
                           e.mouseButton.button == sf::Mouse::Left &&
                           cue.isCharging()) {
                    fireShot();
                }
                break;

            case STATE_BALL_IN_HAND:
                if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
                    pauseGame();
                } else if (e.type == sf::Event::MouseButtonPressed &&
                           e.mouseButton.button == sf::Mouse::Left) {
                    if (ballInHandValid) {
                        balls[0].resetTo(ballInHandPos);
                        cue.setVisible(true);
                        changeState(STATE_AIMING);
                    } else {
                        hud.showMessage("Posisi tidak valid", 1.2f);
                    }
                }
                break;

            case STATE_BALLS_MOVING:
                if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape)
                    pauseGame();
                break;
        }
    }
}

void Game::update(float dt) {
    audio.update(dt);

    switch (state) {
        case STATE_AIMING: {
            sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            cue.aim(mouse);
            cue.updatePull(mouse);
            break;
        }
        case STATE_BALL_IN_HAND: {
            sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            ballInHandPos = table.clampToPlayfield(mouse, BALL_RADIUS);
            ballInHandValid = isValidCueBallPosition(ballInHandPos);
            balls[0].resetTo(ballInHandPos);
            break;
        }
        case STATE_BALLS_MOVING: {
            for (int i = 0; i < PHYSICS_SLICES; ++i) {
                physics.updateMotion(balls, table, dt / (float)PHYSICS_SLICES);
                checkPockets();
                playPhysicsSounds();
            }
            if (physics.allBallsStopped(balls)) {
                physics.stopSlowBalls(balls);
                handleShotFinished();
            }
            break;
        }
        default:
            break;
    }

    hud.tick(dt);
    int targetNum = rules.getLowestBallNumber();
    hud.update(players[0],
               players[1],
               rules.getCurrentIndex(),
               cue.getPowerRatio(),
               targetNum,
               rules.getConsecutiveFouls(0),
               rules.getConsecutiveFouls(1),
               state == STATE_BALL_IN_HAND);
}

void Game::render() {
    window.clear(tableBg());

    if (state != STATE_MAIN_MENU) {
        table.draw(window);
        for (size_t i = 0; i < balls.size(); ++i) balls[i].draw(window);

        if (state == STATE_BALL_IN_HAND) {
            drawBallInHandPreview();
        } else {
            cue.draw(window, balls, table, rules.getLowestBallNumber());
        }

        hud.draw(window);
    }

    if (state == STATE_MAIN_MENU || state == STATE_PAUSED || state == STATE_GAME_OVER)
        menu.draw(window);

    window.display();
}

void Game::startGame() {
    players[0] = Player(1, "Player 1");
    players[1] = Player(2, "Player 2");

    setupBalls();
    rules.startMatch(players);
    physics.resetShotTracking();

    cue.setTarget(&balls[0]);
    cue.setVisible(true);

    changeState(STATE_AIMING);
}

void Game::setupBalls() {
    balls.clear();
    balls.push_back(Ball(0, table.getHeadSpot(), BALL_RADIUS, UI::ballColor(0)));

    static const int layout[9] = {1, 2, 3, 4, 9, 5, 6, 7, 8};
    static const int columns[5] = {1, 2, 3, 2, 1};

    sf::Vector2f rack = table.getRackSpot();
    float dx = BALL_RADIUS * 1.7320508f + 0.5f;
    float dy = 2.f * BALL_RADIUS + 0.5f;

    int idx = 0;
    for (int c = 0; c < 5; ++c) {
        for (int k = 0; k < columns[c]; ++k) {
            float y = rack.y + ((float)k - (float)(columns[c] - 1) / 2.f) * dy;
            int number = layout[idx++];
            balls.push_back(Ball(number, sf::Vector2f(rack.x + (float)c * dx, y),
                                 BALL_RADIUS, UI::ballColor(number)));
        }
    }
}

void Game::fireShot() {
    sf::Vector2f v = cue.shoot();

    if (VectorMath::lengthSq(v) <= 0.f) {
        hud.showMessage("Tarikan terlalu pendek", 1.2f);
        return;
    }

    audio.play(SND_CUE, 0.35f + 0.65f * VectorMath::clamp(VectorMath::length(v) / 1500.f, 0.f, 1.f));

    rules.beginShot();
    physics.resetShotTracking();
    balls[0].setVelocity(v);
    cue.setVisible(false);
    changeState(STATE_BALLS_MOVING);
}

void Game::checkPockets() {
    for (size_t i = 0; i < balls.size(); ++i) {
        Ball& b = balls[i];
        if (b.isPocketed()) continue;
        if (table.detectPocket(b) != -1) {
            b.setPocketed(true);
            rules.registerPocketed(b);
            audio.play(SND_POCKET, 0.9f);
        }
    }
}

void Game::handleShotFinished() {
    if (physics.getFirstBallHit() != -1) {
        rules.registerFirstHit(physics.getFirstBallHit());
    }
    if (physics.hasRailHitAfterContact()) {
        rules.registerRailHitAfterContact();
    }

    ShotResult result = rules.evaluateShot();

    switch (result) {
        case SHOT_GAME_OVER:
            endGame();
            return;

        case SHOT_FOUL: {
            std::string foulDesc = rules.getFoulDescription();
            if (rules.needsRespotNineBall()) {
                respotNineBall();
            }
            rules.nextTurn();
            placeCueBall();
            ballInHandPos = balls[0].getPosition();
            ballInHandValid = isValidCueBallPosition(ballInHandPos);
            cue.setVisible(false);
            hud.showMessage(foulDesc, 2.2f, "FOUL");
            rules.resetShotData();
            changeState(STATE_BALL_IN_HAND);
            return;
        }

        case SHOT_NO_POCKET:
            rules.nextTurn();
            break;

        case SHOT_CONTINUE:
            break;
    }

    rules.resetShotData();
    cue.setVisible(true);
    changeState(STATE_AIMING);
}

void Game::placeCueBall() {
    sf::Vector2f spot = table.getHeadSpot();
    const sf::FloatRect& pf = table.getPlayfield();

    for (int tries = 0; tries < 12; ++tries) {
        sf::Vector2f candidate = table.clampToPlayfield(spot, BALL_RADIUS);
        if (isValidCueBallPosition(candidate)) {
            balls[0].resetTo(candidate);
            return;
        }
        spot.x -= 2.f * BALL_RADIUS + 2.f;
        if (spot.x < pf.left + BALL_RADIUS + 10.f) {
            spot.x = table.getHeadSpot().x;
            spot.y += (tries % 2 == 0 ? 1.f : -1.f) * (2.f * BALL_RADIUS + 4.f);
        }
    }
    balls[0].resetTo(table.clampToPlayfield(table.getHeadSpot(), BALL_RADIUS));
}

void Game::respotNineBall() {
    Ball* nineBall = 0;
    for (size_t i = 1; i < balls.size(); ++i) {
        if (balls[i].getNumber() == 9) {
            nineBall = &balls[i];
            break;
        }
    }
    if (nineBall == 0) return;

    sf::Vector2f spot = table.getRackSpot();
    for (int tries = 0; tries < 12; ++tries) {
        sf::Vector2f candidate = table.clampToPlayfield(spot, BALL_RADIUS);
        bool occupied = false;
        for (size_t k = 0; k < balls.size(); ++k) {
            if (&balls[k] == nineBall || balls[k].isPocketed()) continue;
            if (VectorMath::distance(balls[k].getPosition(), candidate) < 2.f * BALL_RADIUS + 1.5f) {
                occupied = true;
                break;
            }
        }
        if (!occupied && !table.isNearAnyPocket(candidate, BALL_RADIUS * 0.5f)) {
            nineBall->resetTo(candidate);
            return;
        }
        spot.x += 2.f * BALL_RADIUS + 2.f;
    }
    nineBall->resetTo(table.clampToPlayfield(table.getRackSpot(), BALL_RADIUS));
}

bool Game::isValidCueBallPosition(const sf::Vector2f& pos) const {
    if (table.isNearAnyPocket(pos, BALL_RADIUS * 0.35f)) return false;

    for (size_t k = 1; k < balls.size(); ++k) {
        if (!balls[k].isPocketed() &&
            VectorMath::distance(balls[k].getPosition(), pos) < 2.f * BALL_RADIUS + 1.5f) {
            return false;
        }
    }
    return true;
}

void Game::drawBallInHandPreview() {
    sf::Color ringColor = ballInHandValid ? sf::Color(80, 245, 175, 220)
                                          : sf::Color(255, 85, 80, 220);

    sf::CircleShape ring(BALL_RADIUS + 6.f);
    ring.setOrigin(BALL_RADIUS + 6.f, BALL_RADIUS + 6.f);
    ring.setPosition(ballInHandPos);
    ring.setFillColor(sf::Color(ringColor.r, ringColor.g, ringColor.b, 40));
    ring.setOutlineThickness(2.2f);
    ring.setOutlineColor(ringColor);
    window.draw(ring);
}

void Game::changeState(GameState s) {
    state = s;
}

void Game::endGame() {
    cue.setVisible(false);
    menu.setMode(MENU_RESULT);
    menu.setResult(rules.getWinner().getId() == players[1].getId() ? 1 : 0, players,
                   rules.getWinReason());
    changeState(STATE_GAME_OVER);
}

void Game::pauseGame() {
    cue.cancel();
    stateBeforePause = state;
    menu.setMode(MENU_PAUSE);
    changeState(STATE_PAUSED);
}

void Game::resumeGame() {
    changeState(stateBeforePause);
}

void Game::handleMenuAction(MenuAction a) {
    if (a != ACTION_NONE) audio.play(SND_CLICK, 0.8f);

    switch (a) {
        case ACTION_START:
        case ACTION_PLAY_AGAIN:
        case ACTION_RESTART:
            startGame();
            break;
        case ACTION_RESUME:
            resumeGame();
            break;
        case ACTION_TO_MENU:
            menu.setMode(MENU_MAIN);
            changeState(STATE_MAIN_MENU);
            break;
        case ACTION_QUIT:
            window.close();
            break;
        case ACTION_SETTINGS_CHANGED:
            applySettings();
            break;
        case ACTION_NAVIGATE:
            break;
        case ACTION_NONE:
            break;
    }
}
