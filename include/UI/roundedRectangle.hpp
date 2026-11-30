#ifndef ROUNDEDRECTANGLE_HPP
#define ROUNDEDRECTANGLE_HPP

#include <SFML/Graphics/Shape.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>

class roundedRectangle : public sf::Shape
{
private:
    sf::Vector2f _size;
    float _radius;
    std::size_t _cornerSegments;

protected:
    std::size_t getPointCount() const override;
    sf::Vector2f getPoint(std::size_t index) const override;

public:
    explicit roundedRectangle(sf::Vector2f = {}, float = 16.f, std::size_t = 8);

    void setSize(sf::Vector2f);
    sf::Vector2f getSize() const;
    void setRadius(float);
    float getRadius() const;
};

#endif
