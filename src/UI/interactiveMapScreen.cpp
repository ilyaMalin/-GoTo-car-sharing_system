#include "interactiveMapScreen.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Network/Http.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <future>
#include <iterator>
#include <limits>
#include <sstream>
#include <utility>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
    constexpr double MaxMercatorLatitude = 85.05112878;
    constexpr double TileWorldSize = 256.0;

    sf::String utf8(const std::string &value)
    {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    double toRadians(double degrees)
    {
        return degrees * Pi / 180.0;
    }

    struct WorldPoint
    {
        double x = 0.0;
        double y = 0.0;
    };

    WorldPoint geographicToWorld(double latitude, double longitude, int zoom)
    {
        const double mapSize = TileWorldSize * static_cast<double>(1 << zoom);
        const double lat = std::clamp(latitude, -MaxMercatorLatitude, MaxMercatorLatitude);
        const double sinLat = std::sin(toRadians(lat));
        const double x = (longitude + 180.0) / 360.0 * mapSize;
        const double y = (0.5 - std::log((1.0 + sinLat) / (1.0 - sinLat)) / (4.0 * Pi)) * mapSize;
        return {x, y};
    }

    void worldToGeographic(double worldX, double worldY, int zoom, double &latitude, double &longitude)
    {
        const double mapSize = TileWorldSize * static_cast<double>(1 << zoom);
        const double x = std::fmod(std::fmod(worldX, mapSize) + mapSize, mapSize);
        const double y = std::clamp(worldY, 0.0, mapSize);
        longitude = x / mapSize * 360.0 - 180.0;
        const double n = Pi - 2.0 * Pi * y / mapSize;
        latitude = 180.0 / Pi * std::atan(std::sinh(n));
    }

    std::string tileKey(int zoom, int x, int y)
    {
        return std::to_string(zoom) + "/" + std::to_string(x) + "/" + std::to_string(y);
    }

    std::string urlEncode(const std::string &value)
    {
        static constexpr char hex[] = "0123456789ABCDEF";
        std::string encoded;
        encoded.reserve(value.size() * 3);
        for (unsigned char c : value)
        {
            const bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
            if (safe)
                encoded.push_back(static_cast<char>(c));
            else
            {
                encoded.push_back('%');
                encoded.push_back(hex[c >> 4]);
                encoded.push_back(hex[c & 0x0F]);
            }
        }
        return encoded;
    }

    std::vector<interactiveMapScreen::TileCoordinate> makeTileBatch(
        const std::vector<interactiveMapScreen::TileCoordinate> &coordinates,
        std::size_t worker,
        std::size_t workerCount)
    {
        std::vector<interactiveMapScreen::TileCoordinate> batch;
        for (std::size_t i = worker; i < coordinates.size(); i += workerCount)
            batch.push_back(coordinates[i]);
        return batch;
    }

    std::vector<interactiveMapScreen::DownloadedTile> downloadTileBatch(
        const std::vector<interactiveMapScreen::TileCoordinate> &coordinates,
        const std::string &apiKey)
    {
        std::vector<interactiveMapScreen::DownloadedTile> result;
        sf::Http http("https://api.maptiler.com");

        for (const auto &coordinate : coordinates)
        {
            const std::string path = "/maps/streets-v4/256/" +
                                     std::to_string(coordinate.zoom) + "/" +
                                     std::to_string(coordinate.x) + "/" +
                                     std::to_string(coordinate.y) + ".png?key=" + urlEncode(apiKey);

            sf::Http::Request request(path);
            request.setField("Accept", "image/png");
            request.setField("User-Agent", "GoTo-CarSharing/1.0");
            const sf::Http::Response response = http.sendRequest(request, sf::seconds(8.f));
            const auto status = static_cast<unsigned int>(response.getStatus());
            if (status >= 200 && status < 300 && !response.getBody().empty())
                result.push_back({coordinate, response.getBody()});
        }
        return result;
    }

    std::vector<interactiveMapScreen::DownloadedTile> downloadTilesParallel(
        const std::vector<interactiveMapScreen::TileCoordinate> &coordinates,
        const std::string &apiKey)
    {
        constexpr std::size_t WorkerCount = 4;
        std::vector<std::future<std::vector<interactiveMapScreen::DownloadedTile>>> workers;
        workers.reserve(WorkerCount);

        for (std::size_t worker = 0; worker < WorkerCount; ++worker)
        {
            auto batch = makeTileBatch(coordinates, worker, WorkerCount);
            workers.push_back(std::async(std::launch::async,
                                         [batch = std::move(batch), apiKey]()
                                         {
                                             return downloadTileBatch(batch, apiKey);
                                         }));
        }

        std::vector<interactiveMapScreen::DownloadedTile> all;
        for (auto &worker : workers)
        {
            auto part = worker.get();
            all.insert(all.end(), std::make_move_iterator(part.begin()), std::make_move_iterator(part.end()));
        }
        return all;
    }

    void centerText(sf::Text &text, const sf::FloatRect &bounds)
    {
        const auto textBounds = text.getLocalBounds();
        text.setPosition({bounds.position.x + (bounds.size.x - textBounds.size.x) / 2.f - textBounds.position.x,
                          bounds.position.y + (bounds.size.y - textBounds.size.y) / 2.f - textBounds.position.y});
    }

    float distanceSquared(sf::Vector2f left, sf::Vector2f right)
    {
        const float dx = left.x - right.x;
        const float dy = left.y - right.y;
        return dx * dx + dy * dy;
    }
}

interactiveMapScreen::interactiveMapScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font),
      _title(font, "Explore map", 54),
      _subtitle(font, "Available cars around you", 21),
      _mapHint(font, "Drag map with left, middle or right mouse button · wheel to zoom · select a car", 14),
      _attribution(font, "© MapTiler · © OpenStreetMap contributors", 12),
      _zoomLabel(font, "16x", 15),
      _statusText(font, "Loading map tiles...", 18),
      _mapFrame({MapWidth, MapHeight}, 22.f),
      _detailsPanel({736.f, 154.f}, 20.f),
      _zoomInButton({42.f, 42.f}, 12.f),
      _zoomOutButton({42.f, 42.f}, 12.f),
      _rentButton({190.f, 54.f}, 14.f),
      _finishButton({190.f, 54.f}, 14.f),
      _zoomInText(font, "+", 26),
      _zoomOutText(font, "-", 26),
      _vehicleName(font, "", 27),
      _vehicleMeta(font, "", 17),
      _vehicleRate(font, "", 20),
      _actionText(font, "Click a vehicle marker to see details and rent it.", 17),
      _darkTheme(refSwitch.isDarkTheme()),
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({72.f, 36.f});
    _subtitle.setPosition({76.f, 102.f});
    _mapFrame.setPosition({MapLeft, MapTop});
    _mapHint.setPosition({48.f, 888.f});
    _attribution.setPosition({48.f, 913.f});
    _statusText.setPosition({52.f, 168.f});

    _zoomInButton.setPosition({706.f, 170.f});
    _zoomOutButton.setPosition({706.f, 218.f});
    centerText(_zoomInText, {{706.f, 170.f}, {42.f, 42.f}});
    centerText(_zoomOutText, {{706.f, 218.f}, {42.f, 42.f}});
    _zoomLabel.setPosition({706.f, 268.f});

    _detailsPanel.setPosition({32.f, 940.f});
    _vehicleName.setPosition({58.f, 956.f});
    _vehicleMeta.setPosition({60.f, 1000.f});
    _vehicleRate.setPosition({60.f, 1030.f});
    _actionText.setPosition({60.f, 1060.f});
    _rentButton.setPosition({548.f, 988.f});
    _finishButton.setPosition({548.f, 988.f});
    _rentButton.setOutlineThickness(0.f);
    _finishButton.setOutlineThickness(0.f);

    addButton(font, "Back to search options", 19, {32.f, 1110.f}, {736.f, 56.f}, STATEWIN::MAP);

    const char *key = std::getenv("GOTO_MAPTILER_API_KEY");
    if (key && *key)
        _mapApiKey = key;
    else
        _mapKeyMissing = true;

    applyLanguage();
    loadInventory();
}

void interactiveMapScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Explore map"));
    _subtitle.setString(localizedString(language, "Available cars around you"));
    _mapHint.setString(localizedString(language, "Drag map with left, middle or right mouse button · wheel to zoom · select a car"));
    _attribution.setString(localizedString(language, "© MapTiler · © OpenStreetMap contributors"));
    _statusText.setString(localizedString(language, _mapKeyMissing
                                                        ? "MapTiler API key is missing. Set GOTO_MAPTILER_API_KEY."
                                                        : (_tileLoading ? "Loading map tiles..." : _tileStatusKey)));
    _screenLanguage = language;
}

void interactiveMapScreen::loadInventory()
{
    _vehicles.clear();
    _inventoryError.clear();
    _vehicles = loadVehicleSearchInventory(_inventoryError);
}

void interactiveMapScreen::onEnter()
{
    _dragging = false;
    _referenceSwitch.refreshVehicleReservations();
    // Successful tiles remain cached; clearing this set allows failed requests
    // (for example a temporary network outage) to be retried on the next visit.
    _requestedTileKeys.clear();
    loadInventory();
    if (_referenceSwitch.hasMapCenter())
    {
        _centerLatitude = _referenceSwitch.mapCenterLatitude();
        _centerLongitude = _referenceSwitch.mapCenterLongitude();
    }
    else
    {
        const auto firstAvailable = std::find_if(_vehicles.begin(), _vehicles.end(), [](const auto &vehicle)
                                                 { return vehicle.available; });
        if (firstAvailable != _vehicles.end())
        {
            _centerLatitude = firstAvailable->latitude;
            _centerLongitude = firstAvailable->longitude;
        }
        else
        {
            _centerLatitude = 53.9006;
            _centerLongitude = 27.5665;
        }
        _referenceSwitch.setMapCenter(_centerLatitude, _centerLongitude);
    }

    _selectedVehicleId = -1;
    _hoveredVehicleId = -1;
    _tilesDirty = true;
    updateActionPanel();
}

std::string tileKeyFor(const interactiveMapScreen::TileCoordinate &coordinate)
{
    return tileKey(coordinate.zoom, coordinate.x, coordinate.y);
}

void interactiveMapScreen::rebuildVisibleTiles()
{
    _visibleTiles.clear();
    const WorldPoint center = geographicToWorld(_centerLatitude, _centerLongitude, _zoom);
    const double left = center.x - MapWidth / 2.0;
    const double top = center.y - MapHeight / 2.0;
    const int worldTileCount = 1 << _zoom;

    const int minX = static_cast<int>(std::floor(left / TileWorldSize));
    const int maxX = static_cast<int>(std::floor((left + MapWidth) / TileWorldSize));
    const int minY = static_cast<int>(std::floor(top / TileWorldSize));
    const int maxY = static_cast<int>(std::floor((top + MapHeight) / TileWorldSize));

    for (int rawY = minY; rawY <= maxY; ++rawY)
    {
        if (rawY < 0 || rawY >= worldTileCount)
            continue;
        for (int rawX = minX; rawX <= maxX; ++rawX)
        {
            const int wrappedX = ((rawX % worldTileCount) + worldTileCount) % worldTileCount;
            TileCoordinate request{_zoom, wrappedX, rawY};
            const float screenX = MapLeft + static_cast<float>(rawX * TileWorldSize - left);
            const float screenY = MapTop + static_cast<float>(rawY * TileWorldSize - top);
            _visibleTiles.push_back({request, {screenX, screenY}});
        }
    }
    _tilesDirty = false;
}

void interactiveMapScreen::requestMissingTiles()
{
    if (_mapKeyMissing || _tileLoading || _mapApiKey.empty())
        return;

    std::vector<TileCoordinate> missing;
    for (const auto &visible : _visibleTiles)
    {
        const std::string key = tileKeyFor(visible.request);
        if (_tileTextures.contains(key) || _requestedTileKeys.contains(key))
            continue;
        _requestedTileKeys.insert(key);
        missing.push_back(visible.request);
    }

    if (missing.empty())
        return;

    _tileLoading = true;
    _tileStatusKey = "Loading map tiles...";
    _statusText.setString(localizedString(_referenceSwitch.language(), _tileStatusKey));
    const std::string apiKey = _mapApiKey;
    _tileFuture = std::async(std::launch::async, [missing = std::move(missing), apiKey]()
                             { return downloadTilesParallel(missing, apiKey); });
}

void interactiveMapScreen::receiveTiles()
{
    if (!_tileLoading || !_tileFuture.valid() ||
        _tileFuture.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return;

    try
    {
        auto downloaded = _tileFuture.get();
        std::size_t loaded = 0;
        for (auto &tile : downloaded)
        {
            auto texture = std::make_unique<sf::Texture>();
            if (texture->loadFromMemory(tile.bytes.data(), tile.bytes.size()))
            {
                _tileTextures[tileKeyFor(tile.coordinate)] = std::move(texture);
                ++loaded;
            }
        }

        _tileLoading = false;
        if (loaded == 0 && _tileTextures.empty())
            _tileStatusKey = "Map tiles could not be loaded. Check your MapTiler key and connection.";
        else
            _tileStatusKey.clear();
        _statusText.setString(localizedString(_referenceSwitch.language(), _tileStatusKey));
    }
    catch (...)
    {
        _tileLoading = false;
        _tileStatusKey = "Map tiles could not be loaded. Check your MapTiler key and connection.";
        _statusText.setString(localizedString(_referenceSwitch.language(), _tileStatusKey));
    }
}

void interactiveMapScreen::changeZoom(int delta)
{
    const int nextZoom = std::clamp(_zoom + delta, 13, 19);
    if (nextZoom == _zoom)
        return;
    _zoom = nextZoom;
    _tilesDirty = true;
    _zoomLabel.setString(std::to_string(_zoom) + "x");
    _referenceSwitch.setMapCenter(_centerLatitude, _centerLongitude);
}

void interactiveMapScreen::panByPixels(float dx, float dy)
{
    WorldPoint center = geographicToWorld(_centerLatitude, _centerLongitude, _zoom);
    center.x -= dx;
    center.y -= dy;
    worldToGeographic(center.x, center.y, _zoom, _centerLatitude, _centerLongitude);
    _referenceSwitch.setMapCenter(_centerLatitude, _centerLongitude);
    _tilesDirty = true;
}

sf::Vector2f interactiveMapScreen::vehicleScreenPosition(const VehicleSearchSnapshot &vehicle) const
{
    const WorldPoint center = geographicToWorld(_centerLatitude, _centerLongitude, _zoom);
    const WorldPoint point = geographicToWorld(vehicle.latitude, vehicle.longitude, _zoom);
    return {MapLeft + static_cast<float>(point.x - center.x + MapWidth / 2.0),
            MapTop + static_cast<float>(point.y - center.y + MapHeight / 2.0)};
}

const VehicleSearchSnapshot *interactiveMapScreen::findVehicle(int id) const
{
    const auto found = std::find_if(_vehicles.begin(), _vehicles.end(), [id](const auto &vehicle)
                                    { return vehicle.id == id; });
    return found == _vehicles.end() ? nullptr : &*found;
}

const VehicleSearchSnapshot *interactiveMapScreen::activeVehicle() const
{
    const User *user = _referenceSwitch.currentUser();
    if (!user || !user->history().current())
        return nullptr;
    return findVehicle(user->history().current()->vehicleId);
}

bool interactiveMapScreen::vehicleCanBeShown(const VehicleSearchSnapshot &vehicle) const
{
    return vehicle.available && !_referenceSwitch.isVehicleRented(vehicle.id);
}

int interactiveMapScreen::hitTestVehicle(sf::Vector2f position) const
{
    int found = -1;
    float bestDistance = 22.f * 22.f;
    for (const auto &vehicle : _vehicles)
    {
        if (!vehicleCanBeShown(vehicle))
            continue;
        const sf::Vector2f point = vehicleScreenPosition(vehicle);
        if (point.x < MapLeft || point.x > MapLeft + MapWidth ||
            point.y < MapTop || point.y > MapTop + MapHeight)
            continue;
        const float distance = distanceSquared(point, position);
        if (distance <= bestDistance)
        {
            bestDistance = distance;
            found = vehicle.id;
        }
    }
    return found;
}

void interactiveMapScreen::updateHover(sf::Vector2f position)
{
    _hoveredVehicleId = hitTestVehicle(position);
    if (_hoveredVehicleId >= 0)
    {
        _selectedVehicleId = _hoveredVehicleId;
        updateActionPanel();
    }
    _rentActionHovered = _rentButton.getGlobalBounds().contains(position);
    _finishActionHovered = _finishButton.getGlobalBounds().contains(position);
}

void interactiveMapScreen::updateActionPanel()
{
    const User *user = _referenceSwitch.currentUser();
    if (user && user->history().hasActive())
    {
        const RentalRecord *active = user->history().current();
        const VehicleSearchSnapshot *vehicle = active ? findVehicle(active->vehicleId) : nullptr;
        const std::string activeName = localizedText(_referenceSwitch.language(), "Active vehicle") +
                                       (vehicle ? ": " + vehicle->model : " #" + std::to_string(active->vehicleId));
        _vehicleName.setString(utf8(activeName));
        _vehicleMeta.setString(vehicle ? utf8(vehicle->plate) : sf::String{});
        if (vehicle && vehicle->hourlyRate > 0.0)
        {
            std::ostringstream rate;
            rate.setf(std::ios::fixed);
            rate.precision(2);
            rate << vehicle->hourlyRate << " " << localizedText(_referenceSwitch.language(), "BYN / hour");
            _vehicleRate.setString(utf8(rate.str()));
            _actionText.setString(localizedString(_referenceSwitch.language(), "DEMO RATE · billed per minute"));
        }
        else
        {
            _vehicleRate.setString("");
            _actionText.setString(localizedString(_referenceSwitch.language(), "This vehicle has no configured hourly rate."));
        }
        return;
    }

    const VehicleSearchSnapshot *vehicle = findVehicle(_selectedVehicleId);
    if (!vehicle)
    {
        _vehicleName.setString("");
        _vehicleMeta.setString("");
        _vehicleRate.setString("");
        _actionText.setString(localizedString(_referenceSwitch.language(), "Click a vehicle marker to see details and rent it."));
        return;
    }

    _vehicleName.setString(utf8(vehicle->model));
    _vehicleMeta.setString(utf8(vehicle->plate));
    if (vehicle->hourlyRate > 0.0)
    {
        std::ostringstream rate;
        rate.setf(std::ios::fixed);
        rate.precision(2);
        rate << vehicle->hourlyRate << " " << localizedText(_referenceSwitch.language(), "BYN / hour");
        _vehicleRate.setString(utf8(rate.str()));
        _actionText.setString(localizedString(_referenceSwitch.language(), "DEMO RATE · billed per minute"));
    }
    else
    {
        _vehicleRate.setString("");
        _actionText.setString(localizedString(_referenceSwitch.language(), "This vehicle has no configured hourly rate."));
    }
}

void interactiveMapScreen::drawVehicleMarker(
    sf::RenderWindow &window,
    const VehicleSearchSnapshot &vehicle,
    bool hovered,
    bool selected) const
{
    const sf::Vector2f position = vehicleScreenPosition(vehicle);
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());

    sf::CircleShape halo(hovered || selected ? 18.f : 14.f);
    const float haloRadius = hovered || selected ? 18.f : 14.f;
    halo.setOrigin({haloRadius, haloRadius});
    halo.setPosition(position);
    halo.setFillColor(sf::Color(37, 99, 235, selected ? 90 : 55));
    window.draw(halo);

    sf::CircleShape marker(hovered || selected ? 10.f : 8.f);
    const float radius = hovered || selected ? 10.f : 8.f;
    marker.setOrigin({radius, radius});
    marker.setPosition(position);
    marker.setFillColor(selected ? colors.accent : sf::Color(22, 163, 106));
    marker.setOutlineThickness(3.f);
    marker.setOutlineColor(sf::Color::White);
    window.draw(marker);

    sf::CircleShape center(2.5f);
    center.setOrigin({2.5f, 2.5f});
    center.setPosition(position);
    center.setFillColor(sf::Color::White);
    window.draw(center);
}

void interactiveMapScreen::drawMap(sf::RenderWindow &window) const
{
    const sf::View baseView = window.getView();
    const sf::Vector2f baseSize = baseView.getSize();
    const sf::FloatRect baseViewport = baseView.getViewport();

    sf::View mapView(sf::FloatRect({MapLeft, MapTop}, {MapWidth, MapHeight}));
    const sf::FloatRect clippedViewport(
        {baseViewport.position.x + (MapLeft / baseSize.x) * baseViewport.size.x,
         baseViewport.position.y + (MapTop / baseSize.y) * baseViewport.size.y},
        {(MapWidth / baseSize.x) * baseViewport.size.x,
         (MapHeight / baseSize.y) * baseViewport.size.y});
    mapView.setViewport(clippedViewport);
    window.setView(mapView);

    for (const auto &visible : _visibleTiles)
    {
        const auto found = _tileTextures.find(tileKeyFor(visible.request));
        if (found == _tileTextures.end())
            continue;
        sf::Sprite tile(*found->second);
        tile.setPosition(visible.position);
        window.draw(tile);
    }

    for (const auto &vehicle : _vehicles)
    {
        if (!vehicleCanBeShown(vehicle))
            continue;
        const auto position = vehicleScreenPosition(vehicle);
        if (position.x < MapLeft - 20.f || position.x > MapLeft + MapWidth + 20.f ||
            position.y < MapTop - 20.f || position.y > MapTop + MapHeight + 20.f)
            continue;
        drawVehicleMarker(window, vehicle,
                          vehicle.id == _hoveredVehicleId,
                          vehicle.id == _selectedVehicleId);
    }

    window.setView(baseView);
}

void interactiveMapScreen::handleRentAction()
{
    const User *user = _referenceSwitch.currentUser();
    if (user && user->history().hasActive())
        return;
    const VehicleSearchSnapshot *vehicle = findVehicle(_selectedVehicleId);
    if (!vehicle)
        return;
    if (_referenceSwitch.startRental(*vehicle))
    {
        _selectedVehicleId = -1;
        loadInventory();
        updateActionPanel();
    }
}

void interactiveMapScreen::handleFinishAction()
{
    const VehicleSearchSnapshot *vehicle = activeVehicle();
    if (!vehicle || vehicle->hourlyRate <= 0.0)
    {
        _referenceSwitch.notify("This vehicle has no configured hourly rate.", NotifyType::Error, 5.f);
        return;
    }
    if (_referenceSwitch.finishCurrentRental(vehicle->hourlyRate))
    {
        _selectedVehicleId = -1;
        loadInventory();
        updateActionPanel();
    }
}

void interactiveMapScreen::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    auto drawText = [&](const sf::Text &source, sf::Color color)
    {
        auto copy = source;
        copy.setFillColor(color);
        window.draw(copy);
    };

    drawText(_title, colors.text);
    drawText(_subtitle, colors.muted);

    auto mapFrame = _mapFrame;
    mapFrame.setFillColor(_referenceSwitch.isDarkTheme()
                              ? sf::Color(20, 29, 42)
                              : sf::Color(226, 234, 243));
    mapFrame.setOutlineThickness(1.5f);
    mapFrame.setOutlineColor(colors.border);
    window.draw(mapFrame);

    drawMap(window);

    auto zoomIn = _zoomInButton;
    zoomIn.setFillColor(colors.card);
    zoomIn.setOutlineThickness(1.f);
    zoomIn.setOutlineColor(colors.border);
    window.draw(zoomIn);
    auto zoomOut = _zoomOutButton;
    zoomOut.setFillColor(colors.card);
    zoomOut.setOutlineThickness(1.f);
    zoomOut.setOutlineColor(colors.border);
    window.draw(zoomOut);
    drawText(_zoomInText, colors.text);
    drawText(_zoomOutText, colors.text);
    drawText(_zoomLabel, colors.text);

    if (_mapKeyMissing || _tileTextures.empty() || !_tileStatusKey.empty())
        drawText(_statusText, colors.text);

    drawText(_mapHint, colors.muted);
    drawText(_attribution, colors.muted);

    auto details = _detailsPanel;
    details.setFillColor(colors.card);
    details.setOutlineThickness(1.2f);
    details.setOutlineColor(colors.border);
    window.draw(details);

    const User *user = _referenceSwitch.currentUser();
    if (user && user->history().hasActive())
    {
        drawText(_vehicleName, colors.text);
        drawText(_vehicleMeta, colors.muted);
        drawText(_vehicleRate, colors.accent);
        drawText(_actionText, colors.muted);
        const auto *vehicle = activeVehicle();
        auto finishButton = _finishButton;
        finishButton.setFillColor(vehicle && vehicle->hourlyRate > 0.0
                                      ? (_finishActionHovered ? colors.accentHover : colors.accent)
                                      : colors.cardRaised);
        window.draw(finishButton);
        sf::Text finishText(_font, localizedString(_referenceSwitch.language(), "Finish rental"), 19);
        centerText(finishText, {{548.f, 988.f}, {190.f, 54.f}});
        finishText.setFillColor(sf::Color::White);
        window.draw(finishText);
    }
    else if (const auto *selected = findVehicle(_selectedVehicleId))
    {
        drawText(_vehicleName, colors.text);
        drawText(_vehicleMeta, colors.muted);
        drawText(_vehicleRate, colors.accent);
        drawText(_actionText, colors.muted);
        auto rentButton = _rentButton;
        rentButton.setFillColor(selected->hourlyRate > 0.0
                                    ? (_rentActionHovered ? colors.accentHover : colors.accent)
                                    : colors.cardRaised);
        window.draw(rentButton);
        sf::Text rentText(_font, localizedString(_referenceSwitch.language(), "Start rental"), 19);
        centerText(rentText, {{548.f, 988.f}, {190.f, 54.f}});
        rentText.setFillColor(sf::Color::White);
        window.draw(rentText);
    }
    else
    {
        drawText(_actionText, colors.muted);
    }

    drawButtons(window);
}

void interactiveMapScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
    {
        applyLanguage();
        updateActionPanel();
    }

    if (_darkTheme != _referenceSwitch.isDarkTheme())
        _darkTheme = _referenceSwitch.isDarkTheme();

    receiveTiles();
    if (_tilesDirty)
        rebuildVisibleTiles();
    requestMissingTiles();
    updateActionPanel();
}

void interactiveMapScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    if (const auto *wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        const auto position = window.mapPixelToCoords(wheel->position);
        if (sf::FloatRect({MapLeft, MapTop}, {MapWidth, MapHeight}).contains(position))
            changeZoom(wheel->delta > 0.f ? 1 : -1);
        return;
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseMoved>())
    {
        const auto position = window.mapPixelToCoords(mouse->position);
        if (_dragging)
        {
            const sf::Vector2f delta = position - _lastMousePosition;
            panByPixels(delta.x, delta.y);
            _lastMousePosition = position;
        }
        else
        {
            updateHover(position);
        }
        return;
    }

    if (const auto *released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (_dragging && released->button == _dragButton)
            _dragging = false;
        return;
    }

    if (const auto *pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const auto position = window.mapPixelToCoords(pressed->position);
        const bool left = pressed->button == sf::Mouse::Button::Left;
        const bool panButton = left || pressed->button == sf::Mouse::Button::Middle ||
                               pressed->button == sf::Mouse::Button::Right;
        if (!panButton)
            return;

        // UI controls keep their normal left-click behavior.
        if (left && _zoomInButton.getGlobalBounds().contains(position))
        {
            changeZoom(1);
            return;
        }
        if (left && _zoomOutButton.getGlobalBounds().contains(position))
        {
            changeZoom(-1);
            return;
        }

        const User *user = _referenceSwitch.currentUser();
        if (left && user && user->history().hasActive())
        {
            if (_finishButton.getGlobalBounds().contains(position))
            {
                handleFinishAction();
                return;
            }
        }
        else if (left && _rentButton.getGlobalBounds().contains(position))
        {
            handleRentAction();
            return;
        }

        if (sf::FloatRect({MapLeft, MapTop}, {MapWidth, MapHeight}).contains(position))
        {
            _dragging = true;
            _dragButton = pressed->button;
            _lastMousePosition = position;

            // A left click selects a marker; dragging still pans the map from
            // that point. Middle/right buttons are dedicated pan gestures.
            if (left)
            {
                const int vehicleId = hitTestVehicle(position);
                _selectedVehicleId = vehicleId;
                updateActionPanel();
            }
        }
        return;
    }

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        constexpr float KeyboardPanStep = 72.f;
        switch (key->code)
        {
        case sf::Keyboard::Key::Left:
            panByPixels(-KeyboardPanStep, 0.f);
            break;
        case sf::Keyboard::Key::Right:
            panByPixels(KeyboardPanStep, 0.f);
            break;
        case sf::Keyboard::Key::Up:
            panByPixels(0.f, -KeyboardPanStep);
            break;
        case sf::Keyboard::Key::Down:
            panByPixels(0.f, KeyboardPanStep);
            break;
        case sf::Keyboard::Key::Escape:
            _dragging = false;
            _referenceSwitch.setStateWin(STATEWIN::MAP);
            break;
        default:
            break;
        }
    }
}
