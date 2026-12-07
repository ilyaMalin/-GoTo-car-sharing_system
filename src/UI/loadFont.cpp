#include "loadFont.hpp"

#include <array>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
bool tryLoadFromPath(sf::Font &font, const char *path)
{
    static std::vector<char> buffer;
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;

    buffer.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !buffer.empty() && font.openFromMemory(buffer.data(), buffer.size());
}
} // namespace

void loadFont(sf::Font &font, const char *pathToFont)
{
    // Prefer modern sans-serif fonts if available; fall back to the bundled font.
    static constexpr std::array<const char *, 8> preferredFonts{
        "assets/fonts/Inter-Regular.ttf",
        "assets/fonts/Inter.ttf",
        "assets/fonts/Roboto-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"};

    for (const char *candidate : preferredFonts)
    {
        if (tryLoadFromPath(font, candidate))
            return;
    }

    if (pathToFont && tryLoadFromPath(font, pathToFont))
        return;

    throw std::runtime_error("Font not found: " + std::string(pathToFont ? pathToFont : ""));
}
