#pragma once

#include "VehicleSearchData.hpp"
#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"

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
    sf::Text _title;
    sf::Text _subtitle;
    sf::Text _addressLabel;
    sf::Text _radiusText;
    sf::Text _searchButtonText;
    sf::Text _resultsHeading;
    sf::Text _statusText;
    sf::Text _resolvedAddressText;
    sf::Text _pageText;
    sf::Text _attributionText;

    roundedRectangle _searchPanel;
    roundedRectangle _searchButton;
    roundedRectangle _radiusBadge;
    roundedRectangle _previousButton;
    roundedRectangle _nextButton;
    sf::Text _previousText;
    sf::Text _nextText;

    inputBox _addressInput;
    std::future<GeocodeResult> _geocodeFuture;
    bool _searching = false;
    bool _searchHovered = false;
    int _hoveredRentResult = -1;
    bool _darkTheme = false;
    std::string _screenLanguage;
    std::string _statusKey = "Enter an address to search for nearby cars.";
    std::string _resolvedAddress;
    std::vector<NearbyVehicleResult> _results;
    std::size_t _page = 0;

    void applyLanguage();
    void setStatus(const std::string &key);
    void startSearch();
    void finishSearch(GeocodeResult result);
    void drawResultCard(sf::RenderWindow &, const NearbyVehicleResult &, float y, bool rentHovered) const;

public:
    addressSearchScreen(referenceSwitch &, const sf::Font &);
    ~addressSearchScreen() override = default;

    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};
