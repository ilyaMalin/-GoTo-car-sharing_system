#include "db/AuthService.hpp"
#include "db/Database.hpp"
#include "db/TableRental.hpp"
#include "db/TableUser.hpp"
#include "loadFont.hpp"
#include "referenceSwitch.hpp"
#include "updateView.hpp"

#include <SFML/Graphics.hpp>
#include <exception>
#include <iostream>

int main()
{
    Database db("goto.db");
    TableUser users(db);
    TableRental rentals(db);
    users.createTable();
    rentals.createTable();
    AuthService auth(users, rentals);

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

    sf::RenderWindow window(sf::VideoMode({1100, 820}), "GoTo", sf::Style::Default);
    window.setFramerateLimit(60);

    const sf::Vector2f inputSize{380.f, 48.f};
    const sf::Vector2f inputPosition{360.f, 340.f};
    referenceSwitch screenManager(auth, users, rentals, font, inputSize, inputPosition);

    sf::View uiView(sf::FloatRect({0.f, 0.f}, {1100.f, 820.f}));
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
        window.clear(screenManager.backgroundColor());
        screenManager.draw(window);
        window.display();
    }

    return 0;
}
