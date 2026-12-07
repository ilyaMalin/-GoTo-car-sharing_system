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
        case '"': result.push_back('"'); break;
        case '\\': result.push_back('\\'); break;
        case '/': result.push_back('/'); break;
        case 'b': result.push_back('\b'); break;
        case 'f': result.push_back('\f'); break;
        case 'n': result.push_back('\n'); break;
        case 'r': result.push_back('\r'); break;
        case 't': result.push_back('\t'); break;
        default: result.push_back(escaped); break;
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
        escaped = (!escaped && c == '\\');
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

        const char *cursor = geometry.c_str() + openBracket + 1;
        char *parseEnd = nullptr;
        const double longitude = std::strtod(cursor, &parseEnd);
        if (parseEnd == cursor)
        {
            result.errorKey = "Address not found. Try a more specific address.";
            return result;
        }
        cursor = parseEnd;
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n')
            ++cursor;
        if (*cursor != ',')
        {
            result.errorKey = "Address not found. Try a more specific address.";
            return result;
        }
        ++cursor;
        const double latitude = std::strtod(cursor, &parseEnd);
        if (parseEnd == cursor || !std::isfinite(latitude) || !std::isfinite(longitude) ||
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

sf::FloatRect searchBtnRect()
{
    return {{uiTheme::ContentLeft + 576.f, 152.f}, {180.f, 48.f}};
}

sf::FloatRect resultRentRect(std::size_t row)
{
    const float y = 312.f + static_cast<float>(row) * 124.f;
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 184.f, y + 32.f}, {160.f, 44.f}};
}

sf::FloatRect prevBtnRect()
{
    return {{uiTheme::ContentLeft, 696.f}, {124.f, 38.f}};
}

sf::FloatRect nextBtnRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 124.f, 696.f}, {124.f, 38.f}};
}
} // namespace

addressSearchScreen::addressSearchScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font),
      _addressInput({540.f, 48.f}, {uiTheme::ContentLeft + 24.f, 152.f}, font)
{
    _addressInput.setPlaceholder("Minsk, Nezavisimosti 4");
}

void addressSearchScreen::setStatus(const std::string &key)
{
    _statusKey = key;
}

void addressSearchScreen::startSearch()
{
    if (_searching)
        return;

    const std::string address = trim(_addressInput.getText());
    if (address.empty())
    {
        _resolvedAddress.clear();
        _results.clear();
        setStatus("Enter an address to search for nearby cars.");
        _referenceSwitch.notify("Enter an address to search for nearby cars.", NotifyType::Info);
        return;
    }

    const char *keyValue = std::getenv("GOTO_MAPTILER_API_KEY");
    const std::string apiKey = keyValue ? trim(keyValue) : std::string{};
    if (apiKey.empty())
    {
        setStatus("MapTiler API key is missing. Set GOTO_MAPTILER_API_KEY.");
        _referenceSwitch.notify("MapTiler API key is missing. Set GOTO_MAPTILER_API_KEY.", NotifyType::Error, 5.f);
        return;
    }

    _searching = true;
    _resolvedAddress.clear();
    _results.clear();
    _page = 0;
    setStatus("Searching address...");

    const std::string language = _referenceSwitch.language();
    _geocodeFuture = std::async(std::launch::async, [address, apiKey, language]()
                                { return geocodeAddress(address, apiKey, language); });
}

void addressSearchScreen::finishSearch(GeocodeResult result)
{
    _searching = false;
    if (!result.success)
    {
        setStatus(result.errorKey);
        _referenceSwitch.notify(result.errorKey, NotifyType::Error, 4.5f);
        return;
    }

    _resolvedAddress = result.formattedAddress;
    _referenceSwitch.setMapCenter(result.latitude, result.longitude);
    _referenceSwitch.refreshVehicleReservations();

    std::string loadError;
    const auto vehicles = loadVehicleSearchInventory(loadError);
    if (!loadError.empty())
    {
        setStatus(loadError);
        _referenceSwitch.notify(loadError, NotifyType::Error, 5.f);
        return;
    }

    _results = findNearbyVehicles(vehicles, result.latitude, result.longitude, SearchRadiusMeters);
    _results.erase(
        std::remove_if(_results.begin(), _results.end(),
                       [this](const NearbyVehicleResult &item)
                       { return _referenceSwitch.isVehicleRented(item.vehicle.id); }),
        _results.end());

    _page = 0;
    if (_results.empty())
        setStatus("No available cars found within 200 meters.");
    else
        setStatus("Vehicles within 200 m");
}

void addressSearchScreen::update()
{
    syncLanguage();
    const bool dark = _referenceSwitch.isDarkTheme();
    _addressInput.setTheme(dark);
    _addressInput.setLanguage(_referenceSwitch.language());

    if (_searching && _geocodeFuture.valid() &&
        _geocodeFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready)
    {
        finishSearch(_geocodeFuture.get());
    }
}

void addressSearchScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    _addressInput.handleEvent(event, window);

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Enter && _addressInput.isFocused())
        {
            startSearch();
            return;
        }
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);

            if (searchBtnRect().contains(pos))
            {
                startSearch();
                return;
            }

            const std::size_t startIdx = _page * PageSize;
            for (std::size_t i = 0; i < PageSize && startIdx + i < _results.size(); ++i)
            {
                if (resultRentRect(i).contains(pos))
                {
                    const auto &vehicle = _results[startIdx + i].vehicle;
                    if (_referenceSwitch.startRental(vehicle))
                    {
                        _results.erase(_results.begin() + static_cast<std::ptrdiff_t>(startIdx + i));
                        const std::size_t pageCount = std::max<std::size_t>(1, (_results.size() + PageSize - 1) / PageSize);
                        if (_page >= pageCount)
                            _page = pageCount - 1;
                        if (_results.empty())
                            setStatus("No available cars found within 200 meters.");
                    }
                    return;
                }
            }

            const std::size_t pageCount = std::max<std::size_t>(1, (_results.size() + PageSize - 1) / PageSize);
            if (prevBtnRect().contains(pos) && _page > 0)
            {
                --_page;
                return;
            }
            if (nextBtnRect().contains(pos) && _page + 1 < pageCount)
            {
                ++_page;
                return;
            }
        }
    }

    handleButtonsEvent(event, window);
}

void addressSearchScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    drawSidebar(window, _font, STATEWIN::ADDRESS_SEARCH);
    drawHeader(window, _font, "Search by address", "Find available cars close to your pickup point");

    // 1. Search Card
    const sf::Vector2f searchPos{uiTheme::ContentLeft, 108.f};
    const sf::Vector2f searchSize{uiTheme::ContentWidth, 146.f};
    uiTheme::drawShadowedCard(window, searchPos, searchSize, 18.f, colors.card, colors.border, 1.f, colors.shadow);

    sf::Text addrLbl(_font, localizedString(lang, "Pickup address"), 14);
    addrLbl.setStyle(sf::Text::Bold);
    addrLbl.setFillColor(colors.text);
    addrLbl.setPosition({searchPos.x + 24.f, searchPos.y + 16.f});
    window.draw(addrLbl);

    uiTheme::drawPill(window, _font, {searchPos.x + searchSize.x - 144.f, searchPos.y + 12.f},
                      localizedString(lang, "200 m radius"), 12, colors.accentSoft, colors.accent);

    _addressInput.draw(window);

    const sf::FloatRect sb = searchBtnRect();
    const bool sHover = sb.contains(mouse);
    roundedRectangle sBtn(sb.size, 12.f);
    sBtn.setPosition(sb.position);
    sBtn.setFillColor(sHover ? colors.accentHover : colors.accent);
    window.draw(sBtn);

    sf::Text sTxt(_font, localizedString(lang, _searching ? "Searching address..." : "Search nearby"), 15);
    sTxt.setStyle(sf::Text::Bold);
    sTxt.setFillColor(colors.accentText);
    uiTheme::centerTextInRect(sTxt, sb);
    window.draw(sTxt);

    const std::string statusLine = _resolvedAddress.empty()
                                       ? localizedText(lang, _statusKey)
                                       : (localizedText(lang, _statusKey) + "  ·  " + _resolvedAddress);
    sf::Text stTxt(_font, uiTheme::utf8(statusLine), 13);
    stTxt.setFillColor(colors.muted);
    stTxt.setPosition({searchPos.x + 24.f, searchPos.y + 112.f});
    window.draw(stTxt);

    // 2. Results Heading
    sf::Text resHead(_font, localizedString(lang, "Nearby cars"), 18);
    resHead.setStyle(sf::Text::Bold);
    resHead.setFillColor(colors.text);
    resHead.setPosition({uiTheme::ContentLeft, 274.f});
    window.draw(resHead);

    // 3. Results Cards
    const std::size_t startIdx = _page * PageSize;
    for (std::size_t i = 0; i < PageSize && startIdx + i < _results.size(); ++i)
    {
        const auto &item = _results[startIdx + i];
        const sf::Vector2f rowPos{uiTheme::ContentLeft, 312.f + static_cast<float>(i) * 124.f};
        const sf::Vector2f rowSize{uiTheme::ContentWidth, 108.f};

        uiTheme::drawShadowedCard(window, rowPos, rowSize, 16.f, colors.card, colors.border, 1.f, colors.shadow);

        sf::Text modelTxt(_font, uiTheme::utf8(item.vehicle.model), 18);
        modelTxt.setStyle(sf::Text::Bold);
        modelTxt.setFillColor(colors.text);
        modelTxt.setPosition({rowPos.x + 24.f, rowPos.y + 18.f});
        window.draw(modelTxt);

        const std::string plateStr = item.vehicle.plate.empty()
                                         ? localizedText(lang, "Registration number not specified")
                                         : item.vehicle.plate;
        sf::Text plateTxt(_font, uiTheme::utf8(plateStr), 13);
        plateTxt.setFillColor(colors.muted);
        plateTxt.setPosition({rowPos.x + 24.f, rowPos.y + 46.f});
        window.draw(plateTxt);

        const int meters = static_cast<int>(std::round(item.distanceMeters));
        const float distW = uiTheme::drawPill(window, _font, {rowPos.x + 24.f, rowPos.y + 72.f},
                                              std::to_string(meters) + " m", 12, colors.accentSoft, colors.accent);

        std::ostringstream rate;
        if (item.vehicle.hourlyRate > 0.0)
            rate << std::fixed << std::setprecision(2) << item.vehicle.hourlyRate << " BYN/h";
        else
            rate << localizedText(lang, "Tariff unavailable");

        uiTheme::drawPill(window, _font, {rowPos.x + 34.f + distW, rowPos.y + 72.f},
                          uiTheme::utf8(rate.str()), 12, colors.successSoft, colors.success);

        const sf::FloatRect rb = resultRentRect(i);
        const bool rHover = rb.contains(mouse);
        roundedRectangle rBtn(rb.size, 12.f);
        rBtn.setPosition(rb.position);
        rBtn.setFillColor(rHover ? colors.accentHover : colors.accent);
        window.draw(rBtn);

        sf::Text rTxt(_font, localizedString(lang, "Rent this car"), 14);
        rTxt.setStyle(sf::Text::Bold);
        rTxt.setFillColor(colors.accentText);
        uiTheme::centerTextInRect(rTxt, rb);
        window.draw(rTxt);
    }

    // 4. Pagination & Attribution
    const std::size_t pageCount = std::max<std::size_t>(1, (_results.size() + PageSize - 1) / PageSize);
    if (_results.size() > PageSize)
    {
        auto drawPageBtn = [&](sf::FloatRect rect, const std::string &key, bool enabled)
        {
            const bool hovered = enabled && rect.contains(mouse);
            roundedRectangle btn(rect.size, 10.f);
            btn.setPosition(rect.position);
            btn.setFillColor(hovered ? colors.accentSoft : colors.card);
            btn.setOutlineThickness(1.f);
            btn.setOutlineColor(hovered ? colors.accent : colors.border);
            window.draw(btn);

            sf::Text txt(_font, localizedString(lang, key), 13);
            txt.setFillColor(enabled ? (hovered ? colors.accent : colors.text) : colors.subtle);
            uiTheme::centerTextInRect(txt, rect);
            window.draw(txt);
        };

        drawPageBtn(prevBtnRect(), "Previous", _page > 0);
        drawPageBtn(nextBtnRect(), "Next", _page + 1 < pageCount);

        sf::Text pTxt(_font, std::to_string(_page + 1) + " / " + std::to_string(pageCount), 13);
        pTxt.setFillColor(colors.muted);
        uiTheme::centerTextInRect(pTxt, {{uiTheme::ContentLeft, 696.f}, {uiTheme::ContentWidth, 38.f}});
        window.draw(pTxt);
    }

    sf::Text attr(_font, localizedString(lang, "Geocoding by MapTiler · © OpenStreetMap contributors"), 12);
    attr.setFillColor(colors.subtle);
    attr.setPosition({uiTheme::ContentLeft, 760.f});
    window.draw(attr);
}
