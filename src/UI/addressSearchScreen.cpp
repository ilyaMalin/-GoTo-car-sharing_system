#include "addressSearchScreen.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Network/Http.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace
{
    sf::String utf8(const std::string &value)
    {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    std::string trim(const std::string &value)
    {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return {};
        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    bool containsCyrillic(const std::string &value)
    {
        // Russian/Belarusian Cyrillic letters are encoded as D0 xx or D1 xx in UTF-8.
        for (std::size_t i = 0; i + 1 < value.size(); ++i)
        {
            const auto first = static_cast<unsigned char>(value[i]);
            const auto second = static_cast<unsigned char>(value[i + 1]);
            if ((first == 0xD0 || first == 0xD1) && (second & 0xC0) == 0x80)
                return true;
        }
        return false;
    }

    std::string urlEncode(const std::string &value)
    {
        static constexpr char hex[] = "0123456789ABCDEF";
        std::string encoded;
        encoded.reserve(value.size() * 3);
        for (unsigned char c : value)
        {
            const bool unreserved = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                    (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                                    c == '.' || c == '~';
            if (unreserved)
            {
                encoded.push_back(static_cast<char>(c));
            }
            else
            {
                encoded.push_back('%');
                encoded.push_back(hex[c >> 4]);
                encoded.push_back(hex[c & 0x0F]);
            }
        }
        return encoded;
    }

    std::string decodeJsonString(const std::string &raw)
    {
        std::string result;
        for (std::size_t i = 0; i < raw.size(); ++i)
        {
            if (raw[i] != '\\' || i + 1 >= raw.size())
            {
                result.push_back(raw[i]);
                continue;
            }

            const char escaped = raw[++i];
            switch (escaped)
            {
            case '"':
                result.push_back('"');
                break;
            case '\\':
                result.push_back('\\');
                break;
            case '/':
                result.push_back('/');
                break;
            case 'b':
                result.push_back('\b');
                break;
            case 'f':
                result.push_back('\f');
                break;
            case 'n':
                result.push_back('\n');
                break;
            case 'r':
                result.push_back('\r');
                break;
            case 't':
                result.push_back('\t');
                break;
            default:
                result.push_back(escaped);
                break;
            }
        }
        return result;
    }

    std::string extractJsonString(const std::string &json, const std::string &key)
    {
        const std::string token = "\"" + key + "\"";
        const auto keyPosition = json.find(token);
        if (keyPosition == std::string::npos)
            return {};

        const auto colon = json.find(':', keyPosition + token.size());
        if (colon == std::string::npos)
            return {};
        const auto quote = json.find('"', colon + 1);
        if (quote == std::string::npos)
            return {};

        std::string raw;
        bool escaped = false;
        for (std::size_t i = quote + 1; i < json.size(); ++i)
        {
            const char c = json[i];
            if (!escaped && c == '"')
                return decodeJsonString(raw);
            raw.push_back(c);
            if (!escaped && c == '\\')
                escaped = true;
            else
                escaped = false;
        }
        return {};
    }

    addressSearchScreen::GeocodeResult geocodeAddress(
        const std::string &address,
        const std::string &apiKey,
        const std::string &language)
    {
        addressSearchScreen::GeocodeResult result;
        try
        {
            sf::Http http("https://api.maptiler.com");

            // GoTo currently searches vehicles in Belarus. Restrict geocoding to BY
            // so ambiguous street names cannot resolve to another country (e.g. Ukraine).
            // Choose the query language from the actual address text, not the UI language.
            const std::string queryLanguage = containsCyrillic(address)
                                                  ? "ru"
                                                  : (language == "ru" ? "ru" : "en");

            sf::Http::Request request(
                "/geocoding/" + urlEncode(address) +
                ".json?limit=5&country=by&autocomplete=false&language=" +
                queryLanguage + "&key=" + urlEncode(apiKey));
            request.setField("Accept", "application/json");
            request.setField("User-Agent", "GoTo-CarSharing/1.0 (desktop client)");

            const sf::Http::Response response = http.sendRequest(request, sf::seconds(12.f));
            const auto status = static_cast<unsigned int>(response.getStatus());
            if (status == 401 || status == 403)
            {
                result.errorKey = "The MapTiler key was rejected. Check GOTO_MAPTILER_API_KEY.";
                return result;
            }
            if (status == 429)
            {
                result.errorKey = "MapTiler rate limit reached. Please try again later.";
                return result;
            }
            if (status < 200 || status >= 300)
            {
                result.errorKey = "Could not connect to MapTiler. Check your internet connection.";
                return result;
            }

            const std::string body = response.getBody();
            const auto featureStart = body.find("\"features\"");
            const auto geometryStart = body.find("\"geometry\"", featureStart);
            const auto coordinatesStart = body.find("\"coordinates\"", geometryStart);
            if (featureStart == std::string::npos || geometryStart == std::string::npos ||
                coordinatesStart == std::string::npos)
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }

            const std::string geometry = body.substr(geometryStart);
            const auto openBracket = geometry.find('[');
            if (openBracket == std::string::npos)
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }

            const char *coordinateCursor = geometry.c_str() + openBracket + 1;
            char *parseEnd = nullptr;
            const double longitude = std::strtod(coordinateCursor, &parseEnd);
            if (parseEnd == coordinateCursor)
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }
            coordinateCursor = parseEnd;
            while (*coordinateCursor == ' ' || *coordinateCursor == '\t' || *coordinateCursor == '\r' || *coordinateCursor == '\n')
                ++coordinateCursor;
            if (*coordinateCursor != ',')
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }
            ++coordinateCursor;
            const double latitude = std::strtod(coordinateCursor, &parseEnd);
            if (parseEnd == coordinateCursor)
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }
            if (!std::isfinite(latitude) || !std::isfinite(longitude) ||
                latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0)
            {
                result.errorKey = "Address not found. Try a more specific address.";
                return result;
            }

            result.latitude = latitude;
            result.longitude = longitude;
            result.formattedAddress = extractJsonString(body.substr(featureStart), "place_name");
            if (result.formattedAddress.empty())
                result.formattedAddress = address;
            result.success = true;
            return result;
        }
        catch (...)
        {
            result.errorKey = "Could not connect to MapTiler. Check your internet connection.";
            return result;
        }
    }

    void centerText(sf::Text &text, const sf::FloatRect &bounds)
    {
        const auto textBounds = text.getLocalBounds();
        text.setPosition({bounds.position.x + (bounds.size.x - textBounds.size.x) / 2.f - textBounds.position.x,
                          bounds.position.y + (bounds.size.y - textBounds.size.y) / 2.f - textBounds.position.y});
    }
}

addressSearchScreen::addressSearchScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font),
      _title(font, "Search by address", 52),
      _subtitle(font, "Find available cars close to your pickup point", 21),
      _addressLabel(font, "Pickup address", 19),
      _radiusText(font, "200 m radius", 17),
      _searchButtonText(font, "Search nearby", 19),
      _resultsHeading(font, "Nearby cars", 27),
      _statusText(font, "Enter an address to search for nearby cars.", 18),
      _resolvedAddressText(font, "", 16),
      _pageText(font, "", 16),
      _attributionText(font, "Geocoding by MapTiler · © OpenStreetMap contributors", 13),
      _searchPanel({640.f, 260.f}, 24.f),
      _searchButton({226.f, 54.f}, 16.f),
      _radiusBadge({160.f, 40.f}, 18.f),
      _previousButton({116.f, 42.f}, 14.f),
      _nextButton({116.f, 42.f}, 14.f),
      _previousText(font, "Previous", 15),
      _nextText(font, "Next", 15),
      _addressInput({576.f, 56.f}, {112.f, 292.f}, font),
      _darkTheme(refSwitch.isDarkTheme()),
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({80.f, 48.f});
    _subtitle.setPosition({84.f, 116.f});

    _searchPanel.setPosition({80.f, 170.f});
    _addressLabel.setPosition({112.f, 214.f});
    _radiusBadge.setPosition({112.f, 366.f});
    _searchButton.setPosition({462.f, 358.f});
    centerText(_radiusText, {{112.f, 366.f}, {160.f, 40.f}});
    centerText(_searchButtonText, {{462.f, 358.f}, {226.f, 54.f}});

    _resultsHeading.setPosition({80.f, 458.f});
    _statusText.setPosition({84.f, 522.f});
    _resolvedAddressText.setPosition({84.f, 492.f});

    _previousButton.setPosition({476.f, 1008.f});
    _nextButton.setPosition({604.f, 1008.f});
    _pageText.setPosition({80.f, 1020.f});
    centerText(_previousText, {{476.f, 1008.f}, {116.f, 42.f}});
    centerText(_nextText, {{604.f, 1008.f}, {116.f, 42.f}});
    _attributionText.setPosition({84.f, 1060.f});

    _searchButton.setOutlineThickness(0.f);
    _radiusBadge.setOutlineThickness(0.f);
    _previousButton.setOutlineThickness(1.f);
    _nextButton.setOutlineThickness(1.f);

    _addressInput.setTheme(_darkTheme);
    _addressInput.setColor();
    addButton(font, "Back to search options", 19, {80.f, 1100.f}, {640.f, 58.f}, STATEWIN::MAP);
    applyLanguage();
    setStatus(_statusKey);
}

void addressSearchScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Search by address"));
    _subtitle.setString(localizedString(language, "Find available cars close to your pickup point"));
    _addressLabel.setString(localizedString(language, "Pickup address"));
    _radiusText.setString(localizedString(language, "200 m radius"));
    _searchButtonText.setString(localizedString(language, _searching ? "Searching..." : "Search nearby"));
    _resultsHeading.setString(localizedString(language, "Nearby cars"));
    _previousText.setString(localizedString(language, "Previous"));
    _nextText.setString(localizedString(language, "Next"));
    _attributionText.setString(localizedString(language, "Geocoding by MapTiler · © OpenStreetMap contributors"));
    centerText(_radiusText, {{112.f, 366.f}, {160.f, 40.f}});
    centerText(_searchButtonText, {{462.f, 358.f}, {226.f, 54.f}});
    centerText(_previousText, {{476.f, 1008.f}, {116.f, 42.f}});
    centerText(_nextText, {{604.f, 1008.f}, {116.f, 42.f}});
    _statusText.setString(localizedString(language, _statusKey));
    if (!_resolvedAddress.empty())
        _resolvedAddressText.setString(utf8(_resolvedAddress));
    _screenLanguage = language;
}

void addressSearchScreen::setStatus(const std::string &key)
{
    _statusKey = key;
    _statusText.setString(localizedString(_referenceSwitch.language(), key));
}

void addressSearchScreen::startSearch()
{
    if (_searching)
        return;

    const std::string address = trim(_addressInput.getText());
    if (address.empty())
    {
        setStatus("Enter an address to search for nearby cars.");
        return;
    }

    const char *keyValue = std::getenv("GOTO_MAPTILER_API_KEY");
    if (!keyValue || !*keyValue)
    {
        setStatus("MapTiler API key is missing. Set GOTO_MAPTILER_API_KEY.");
        return;
    }

    _results.clear();
    _hoveredRentResult = -1;
    _resolvedAddress.clear();
    _resolvedAddressText.setString("");
    _page = 0;
    _searching = true;
    _searchButtonText.setString(localizedString(_referenceSwitch.language(), "Searching..."));
    centerText(_searchButtonText, {{462.f, 358.f}, {226.f, 54.f}});
    setStatus("Searching for this address...");

    const std::string apiKey = keyValue;
    const std::string language = _referenceSwitch.language();
    _geocodeFuture = std::async(std::launch::async, [address, apiKey, language]()
                                { return geocodeAddress(address, apiKey, language); });
}

void addressSearchScreen::finishSearch(GeocodeResult result)
{
    _searching = false;
    _searchButtonText.setString(localizedString(_referenceSwitch.language(), "Search nearby"));
    centerText(_searchButtonText, {{462.f, 358.f}, {226.f, 54.f}});

    if (!result.success)
    {
        setStatus(result.errorKey.empty()
                      ? "Could not connect to MapTiler. Check your internet connection."
                      : result.errorKey);
        return;
    }

    _resolvedAddress = result.formattedAddress;
    _resolvedAddressText.setString(utf8(_resolvedAddress));
    _referenceSwitch.setMapCenter(result.latitude, result.longitude);
    _referenceSwitch.refreshVehicleReservations();

    std::string inventoryError;
    const auto inventory = loadVehicleSearchInventory(inventoryError);
    if (!inventoryError.empty() && inventoryError.find("invalid row") != std::string::npos)
        _referenceSwitch.notify("Vehicle inventory contains invalid rows. Check assets/vehicles.csv.", NotifyType::Info, 5.f);

    if (inventory.empty())
    {
        setStatus(inventoryError.empty()
                      ? "Vehicle inventory is empty. Add available cars to assets/vehicles.csv."
                      : "No vehicle inventory is configured. Add cars to assets/vehicles.csv.");
        return;
    }

    _results = findNearbyVehicles(inventory, result.latitude, result.longitude, SearchRadiusMeters);
    _results.erase(std::remove_if(_results.begin(), _results.end(), [&](const NearbyVehicleResult &item)
                                  { return _referenceSwitch.isVehicleRented(item.vehicle.id); }),
                   _results.end());
    _page = 0;

    if (_results.empty())
        setStatus("No available cars within 200 m.");
    else
        setStatus("Vehicles within 200 m");
}

void addressSearchScreen::drawResultCard(
    sf::RenderWindow &window,
    const NearbyVehicleResult &result,
    float y,
    bool rentHovered) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());

    constexpr sf::Vector2f cardPosition{80.f, 0.f};
    constexpr sf::Vector2f cardSize{640.f, 140.f};
    constexpr sf::Vector2f rentButtonOffset{440.f, 86.f};
    constexpr sf::Vector2f rentButtonSize{180.f, 42.f};

    roundedRectangle card(cardSize, 20.f);
    card.setPosition({cardPosition.x, y});
    card.setFillColor(colors.card);
    card.setOutlineThickness(1.3f);
    card.setOutlineColor(colors.border);
    window.draw(card);

    // Vehicle name and plate are intentionally larger for comfortable reading.
    sf::Text model(_font, utf8(result.vehicle.model), 28);
    model.setPosition({108.f, y + 17.f});
    model.setFillColor(colors.text);
    window.draw(model);

    const std::string plate = result.vehicle.plate.empty()
                                  ? localizedText(_referenceSwitch.language(), "Registration number not specified")
                                  : result.vehicle.plate;
    sf::Text plateText(_font, utf8(plate), 20);
    plateText.setPosition({110.f, y + 69.f});
    plateText.setFillColor(colors.muted);
    window.draw(plateText);

    std::ostringstream distance;
    distance << std::fixed << std::setprecision(0) << result.distanceMeters << " m";
    sf::Text distanceText(_font, distance.str(), 23);
    distanceText.setPosition({520.f, y + 15.f});
    distanceText.setFillColor(colors.accent);
    window.draw(distanceText);

    sf::Text status(_font, localizedString(_referenceSwitch.language(), "Available"), 18);
    status.setPosition({520.f, y + 49.f});
    status.setFillColor(colors.success);
    window.draw(status);

    std::ostringstream rate;
    rate << std::fixed << std::setprecision(2);
    if (result.vehicle.hourlyRate > 0.0)
        rate << result.vehicle.hourlyRate << " BYN / hour";
    else
        rate << localizedText(_referenceSwitch.language(), "Tariff unavailable");
    sf::Text rateText(_font, utf8(rate.str()), 17);
    rateText.setPosition({108.f, y + 105.f});
    rateText.setFillColor(colors.accent);
    window.draw(rateText);

    roundedRectangle rentButton(rentButtonSize, 13.f);
    rentButton.setPosition({cardPosition.x + rentButtonOffset.x, y + rentButtonOffset.y});
    rentButton.setFillColor(rentHovered ? colors.accentHover : colors.accent);
    rentButton.setOutlineThickness(0.f);
    window.draw(rentButton);

    sf::Text rentText(_font, localizedString(_referenceSwitch.language(), "Rent this car"), 19);
    centerText(rentText,
               {{cardPosition.x + rentButtonOffset.x, y + rentButtonOffset.y}, rentButtonSize});
    rentText.setFillColor(sf::Color::White);
    window.draw(rentText);
}

void addressSearchScreen::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    auto drawText = [&](const sf::Text &source, sf::Color color)
    {
        auto text = source;
        text.setFillColor(color);
        window.draw(text);
    };

    auto panel = _searchPanel;
    panel.setFillColor(colors.card);
    panel.setOutlineThickness(1.4f);
    panel.setOutlineColor(colors.border);
    window.draw(panel);

    drawText(_title, colors.text);
    drawText(_subtitle, colors.muted);
    drawText(_addressLabel, colors.text);
    _addressInput.draw(window);

    auto radiusBadge = _radiusBadge;
    radiusBadge.setFillColor(colors.accentSoft);
    window.draw(radiusBadge);
    drawText(_radiusText, colors.accent);

    auto searchButton = _searchButton;
    searchButton.setFillColor(_searching ? colors.cardRaised : (_searchHovered ? colors.accentHover : colors.accent));
    window.draw(searchButton);
    drawText(_searchButtonText, sf::Color::White);

    drawText(_resultsHeading, colors.text);
    if (!_resolvedAddress.empty())
        drawText(_resolvedAddressText, colors.muted);
    drawText(_statusText, colors.muted);

    const std::size_t pageCount = (_results.size() + PageSize - 1) / PageSize;
    const std::size_t begin = _page * PageSize;
    const std::size_t end = std::min(begin + PageSize, _results.size());
    for (std::size_t i = begin; i < end; ++i)
        drawResultCard(window, _results[i], 560.f + static_cast<float>(i - begin) * 148.f,
                       static_cast<int>(i) == _hoveredRentResult);

    if (pageCount > 1)
    {
        drawText(_pageText, colors.muted);
        auto previous = _previousButton;
        previous.setFillColor(_page > 0 ? colors.cardRaised : colors.card);
        previous.setOutlineColor(colors.border);
        window.draw(previous);
        drawText(_previousText, _page > 0 ? colors.text : colors.muted);
        auto next = _nextButton;
        next.setFillColor(_page + 1 < pageCount ? colors.cardRaised : colors.card);
        next.setOutlineColor(colors.border);
        window.draw(next);
        drawText(_nextText, _page + 1 < pageCount ? colors.text : colors.muted);
    }

    drawText(_attributionText, colors.muted);
    drawButtons(window);
}

void addressSearchScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
        applyLanguage();

    if (_darkTheme != _referenceSwitch.isDarkTheme())
    {
        _darkTheme = _referenceSwitch.isDarkTheme();
        _addressInput.setTheme(_darkTheme);
        _addressInput.setColor();
    }

    if (_searching && _geocodeFuture.valid() &&
        _geocodeFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready)
    {
        try
        {
            finishSearch(_geocodeFuture.get());
        }
        catch (...)
        {
            _searching = false;
            setStatus("Could not connect to MapTiler. Check your internet connection.");
        }
    }

    if (!_results.empty())
    {
        const std::size_t pageCount = (_results.size() + PageSize - 1) / PageSize;
        const std::string page = std::to_string(_page + 1) + " / " + std::to_string(pageCount);
        _pageText.setString(page);
    }
}

void addressSearchScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    if (const auto *mouse = event.getIf<sf::Event::MouseMoved>())
    {
        const auto position = window.mapPixelToCoords(mouse->position);
        _searchHovered = _searchButton.getGlobalBounds().contains(position);
        _hoveredRentResult = -1;

        const std::size_t begin = _page * PageSize;
        const std::size_t end = std::min(begin + PageSize, _results.size());
        for (std::size_t i = begin; i < end; ++i)
        {
            const float cardY = 560.f + static_cast<float>(i - begin) * 148.f;
            const sf::FloatRect rentBounds({520.f, cardY + 86.f}, {180.f, 42.f});
            if (rentBounds.contains(position))
            {
                _hoveredRentResult = static_cast<int>(i);
                break;
            }
        }
        return;
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button != sf::Mouse::Button::Left)
            return;

        const auto position = window.mapPixelToCoords(mouse->position);
        if (_searchButton.getGlobalBounds().contains(position))
        {
            startSearch();
            return;
        }

        const std::size_t begin = _page * PageSize;
        const std::size_t end = std::min(begin + PageSize, _results.size());
        for (std::size_t i = begin; i < end; ++i)
        {
            const float cardY = 560.f + static_cast<float>(i - begin) * 148.f;
            const sf::FloatRect rentBounds({520.f, cardY + 86.f}, {180.f, 42.f});
            if (rentBounds.contains(position))
            {
                const auto vehicle = _results[i].vehicle;
                if (_referenceSwitch.startRental(vehicle))
                {
                    _results.erase(std::remove_if(_results.begin(), _results.end(), [&](const NearbyVehicleResult &item)
                                                  { return item.vehicle.id == vehicle.id; }),
                                   _results.end());
                    if (_page > 0 && _page * PageSize >= _results.size())
                        --_page;
                    setStatus("Rental started successfully.");
                    _referenceSwitch.setStateWin(STATEWIN::INTERACTIVE_MAP);
                }
                return;
            }
        }

        _addressInput.setFocus(_addressInput.getBoxBorder().contains(position));
        if (_previousButton.getGlobalBounds().contains(position) && _page > 0)
        {
            --_page;
            _hoveredRentResult = -1;
            return;
        }
        if (_nextButton.getGlobalBounds().contains(position))
        {
            const std::size_t pageCount = (_results.size() + PageSize - 1) / PageSize;
            if (_page + 1 < pageCount)
                ++_page;
            _hoveredRentResult = -1;
            return;
        }
    }

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (_addressInput.isFocused() && key->code == sf::Keyboard::Key::Enter)
        {
            startSearch();
            return;
        }
    }

    _addressInput.handleEvent(event);
}
