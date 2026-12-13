#ifndef PLAYER_H
#define PLAYER_H

#include <string>

class Player {
public:
    Player(int id = 0, const std::string& name = "");

    void addScore(int points);
    void resetScore();
    int getScore() const;
    const std::string& getName() const;
    int getId() const;

private:
    int id;
    std::string name;
    int score;
};

#endif
