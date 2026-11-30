#include "loadFont.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

void loadFont(sf::Font &font, const char *pathToFont)
{
    static std::vector<char> buffer;

    std::ifstream file(pathToFont, std::ios::binary);

    if (!file)
    {
        throw std::runtime_error("Font not found: " + std::string(pathToFont));
    }

    buffer.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());

    if (buffer.empty() || !font.openFromMemory(buffer.data(), buffer.size()))
    {
        throw std::runtime_error("Failed to load font: " + std::string(pathToFont));
    }
}