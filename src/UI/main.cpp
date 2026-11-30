#include "database.hpp"
#include "referenceSwitch.hpp"
#include "updateView.hpp"
#include "loadFont.hpp"

#include <SFML/Graphics.hpp>
#include <exception>
#include <iostream>

int main()
{
    if (!initializeDatabase())
        return 1;

    sf::Font font;
    try
    {
        loadFont(font, "assets/fonts/times.ttf");
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode({600, 800}), "GoTo", sf::Style::Default);

    const sf::Vector2f inputSize{400.f, 60.f};
    const sf::Vector2f inputPosition{200.f, 400.f};
    referenceSwitch screenManager(font, inputSize, inputPosition);

    sf::View uiView(sf::FloatRect({0.f, 0.f}, {800.f, 1200.f}));
    updateView(window, uiView);

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (event->is<sf::Event::Resized>())
            {
                updateView(window, uiView);
            }
            else
            {
                screenManager.handleEvent(*event, window);
            }
        }

        screenManager.update();
        window.clear({239, 243, 248});
        screenManager.draw(window);
        window.display();
    }

    return 0;
}
