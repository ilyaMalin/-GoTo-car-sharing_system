#pragma once

#include "VehicleSearchData.hpp"
#include "display.hpp"
#include "inputBox.hpp"
#include <SFML/Graphics/Text.hpp>
#include <cstddef>
#include <future>
#include <string>
#include <vector>

class addressSearchScreen : public display
{
public:
    struct GeocodeResult
    {
        bool success = false;
        double latitude = 0.0;
        double longitude = 0.0;
        std::string formattedAddress;
        std::string errorKey;
    };

private:
    static constexpr double SearchRadiusMeters = 200.0;
    static constexpr std::size_t PageSize = 3;

    const sf::Font &_font;
    inputBox _addressInput;
    std::future<GeocodeResult> _geocodeFuture;
    bool _searching = false;
    std::string _statusKey = "Enter an address to search for nearby cars.";
    std::string _resolvedAddress;
    std::vector<NearbyVehicleResult> _results;
    std::size_t _page = 0;

    void setStatus(const std::string &key);
    void startSearch();
    void finishSearch(GeocodeResult result);

public:
    addressSearchScreen(referenceSwitch &refSwitch, const sf::Font &font);
    ~addressSearchScreen() override = default;

    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
};
