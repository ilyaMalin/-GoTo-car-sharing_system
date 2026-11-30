#include "roundedRectangle.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

roundedRectangle::roundedRectangle(sf::Vector2f size, float radius, std::size_t cornerSegments)
    : _size(size), _radius(std::max(0.f, radius)), _cornerSegments(std::max<std::size_t>(1, cornerSegments))
{
    update();
}

void roundedRectangle::setSize(sf::Vector2f size)
{
    _size = size;
    update();
}

sf::Vector2f roundedRectangle::getSize() const
{
    return _size;
}

void roundedRectangle::setRadius(float radius)
{
    _radius = std::max(0.f, radius);
    update();
}

float roundedRectangle::getRadius() const
{
    return _radius;
}

std::size_t roundedRectangle::getPointCount() const
{
    return 4 * (_cornerSegments + 1);
}

sf::Vector2f roundedRectangle::getPoint(std::size_t index) const
{
    const float radius = std::min(_radius, std::max(0.f, std::min(_size.x, _size.y) / 2.f));

    const std::size_t pointsPerCorner = _cornerSegments + 1;
    const std::size_t corner = index / pointsPerCorner;
    const std::size_t point = index % pointsPerCorner;

    const float startAngles[] = {180.f, 270.f, 0.f, 90.f};

    const sf::Vector2f centers[] = {
        {radius, radius},
        {_size.x - radius, radius},
        {_size.x - radius, _size.y - radius},
        {radius, _size.y - radius}};

    const float angle = (startAngles[corner] + 90.f * static_cast<float>(point) / static_cast<float>(_cornerSegments)) * std::numbers::pi_v<float> / 180.f;

    return {centers[corner].x + radius * std::cos(angle),
            centers[corner].y + radius * std::sin(angle)};
}
