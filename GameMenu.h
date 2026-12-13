#ifndef GAMEMENU_H
#define GAMEMENU_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Player.h"
#include "Settings.h"

enum MenuMode {
    MENU_MAIN,
    MENU_PAUSE,
    MENU_RESULT,
    MENU_OPTIONS,
    MENU_HOWTO
};

enum MenuAction {
    ACTION_NONE,
    ACTION_START,
    ACTION_QUIT,
    ACTION_RESUME,
    ACTION_RESTART,
    ACTION_TO_MENU,
    ACTION_PLAY_AGAIN,
    ACTION_NAVIGATE,
    ACTION_SETTINGS_CHANGED
};

class GameMenu {
public:
    explicit GameMenu(Settings& settings);

    void setMode(MenuMode m);
    void setResult(int winnerIndex, const Player players[2], const std::string& reason);
    MenuAction handleInput(const sf::Event& e);
    bool isSubScreen() const;
    void draw(sf::RenderWindow& w);

private:
    enum ItemId {
        ID_START, ID_OPTIONS, ID_HOWTO, ID_QUIT,
        ID_RESUME, ID_RESTART, ID_TO_MENU,
        ID_PLAY_AGAIN, ID_BACK,
        ID_VOLUME, ID_GUIDE
    };

    enum ItemKind { ITEM_BUTTON, ITEM_SLIDER, ITEM_TOGGLE };

    struct Item {
        ItemId id;
        ItemKind kind;
        std::string label;
        sf::FloatRect rect;
        bool primary;
    };

    void rebuild();
    void addItem(ItemId id, ItemKind kind, const std::string& label,
                 float x, float y, float w, float h, bool primary);
    void openSub(MenuMode m, ItemId from);
    void goBack();
    MenuAction activate(int index);
    MenuAction adjust(int index, int direction);
    MenuAction clickAt(float x, float y);
    int itemAt(float x, float y) const;
    void setVolume(int v);

    void drawBackdrop(sf::RenderWindow& w) const;
    void drawCard(sf::RenderWindow& w, const sf::FloatRect& r) const;
    void drawButton(sf::RenderWindow& w, const Item& it, bool selected) const;
    void drawSliderRow(sf::RenderWindow& w, const Item& it, bool selected) const;
    void drawToggleRow(sf::RenderWindow& w, const Item& it, bool selected) const;
    void drawMainHeader(sf::RenderWindow& w) const;
    void drawResult(sf::RenderWindow& w) const;
    void drawHowTo(sf::RenderWindow& w) const;

    Settings* settings;
    MenuMode mode;
    MenuMode backMode;
    ItemId returnFocus;
    int selectedIndex;
    std::vector<Item> items;
    sf::FloatRect card;
    std::string cardTitle;

    int winner;
    std::string names[2];
    int scores[2];
    std::string reason;

    sf::VertexArray backdrop;
    sf::VertexArray glow;
};

#endif
