#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include <string>

namespace UI {

const sf::Font& regular();
const sf::Font& bold();

namespace Palette {
    sf::Color bgDeep();
    sf::Color panel();
    sf::Color panelHover();
    sf::Color border();
    sf::Color gold();
    sf::Color goldSoft();
    sf::Color textMain();
    sf::Color textMuted();
    sf::Color good();
    sf::Color warn();
    sf::Color danger();
}

sf::ConvexShape roundedRect(float x, float y, float w, float h, float r,
                            const sf::Color& fill);

sf::Text textCentered(const std::string& s, bool useBold, unsigned size,
                      const sf::Color& color, float cx, float cy);
sf::Text textLeft(const std::string& s, bool useBold, unsigned size,
                  const sf::Color& color, float x, float cy);
sf::Text textRight(const std::string& s, bool useBold, unsigned size,
                   const sf::Color& color, float x, float cy);

sf::Color ballColor(int number);

void drawBallIcon(sf::RenderTarget& t, int number, float cx, float cy, float r);

}

#endif
