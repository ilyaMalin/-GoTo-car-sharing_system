#include "interactiveMapScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Network/Http.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <utility>

namespace
{
constexpr double Pi = 3.14159265358979323846;

std::string trim(const std::string &value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

double clampLatitude(double lat)
{
    return std::clamp(lat, -85.05112878, 85.05112878);
}

double wrapLongitude(double lon)
{
    while (lon < -180.0) lon += 360.0;
    while (lon >= 180.0) lon -= 360.0;
    return lon;
}

void latLonToWorldPixels(double latitude, double longitude, int zoom, double &outX, double &outY)
{
    const double latRad = clampLatitude(latitude) * Pi / 180.0;
    const double n = std::pow(2.0, zoom);
    const double mapSize = n * 256.0;
    outX = (wrapLongitude(longitude) + 180.0) / 360.0 * mapSize;
    outY = (1.0 - std::log(std::tan(latRad) + 1.0 / std::cos(latRad)) / Pi) * 0.5 * mapSize;
}

void worldPixelsToLatLon(double x, double y, int zoom, double &outLat, double &outLon)
{
    const double n = std::pow(2.0, zoom);
    const double mapSize = n * 256.0;
    outLon = wrapLongitude(x / mapSize * 360.0 - 180.0);
    const double mercN = Pi - 2.0 * Pi * std::clamp(y, 0.0, mapSize) / mapSize;
    outLat = clampLatitude(180.0 / Pi * std::atan(std::sinh(mercN)));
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
    const std::vector<interactiveMapScreen::TileCoordinate> &coords,
    std::size_t worker,
    std::size_t workerCount)
{
    std::vector<interactiveMapScreen::TileCoordinate> batch;
    for (std::size_t i = worker; i < coords.size(); i += workerCount)
        batch.push_back(coords[i]);
    return batch;
}

std::vector<interactiveMapScreen::DownloadedTile> downloadTileBatch(
    const std::vector<interactiveMapScreen::TileCoordinate> &coords,
    const std::string &apiKey)
{
    std::vector<interactiveMapScreen::DownloadedTile> result;
    sf::Http http("https://api.maptiler.com");

    for (const auto &c : coords)
    {
        const std::string path = "/maps/streets-v4/256/" +
                                 std::to_string(c.zoom) + "/" +
                                 std::to_string(c.x) + "/" +
                                 std::to_string(c.y) + ".png?key=" + urlEncode(apiKey);
        sf::Http::Request req(path);
        req.setField("Accept", "image/png");
        req.setField("User-Agent", "GoTo-CarSharing/1.0");
        const sf::Http::Response res = http.sendRequest(req, sf::seconds(8.f));
        const auto status = static_cast<unsigned int>(res.getStatus());
        if (status >= 200 && status < 300 && !res.getBody().empty())
            result.push_back({c, res.getBody()});
    }
    return result;
}

sf::FloatRect mapRect()
{
    return {{284.f, 108.f}, {780.f, 508.f}};
}

sf::FloatRect zoomInRect()
{
    return {{284.f + 780.f - 54.f, 124.f}, {40.f, 40.f}};
}

sf::FloatRect zoomOutRect()
{
    return {{284.f + 780.f - 54.f, 170.f}, {40.f, 40.f}};
}

sf::FloatRect recenterRect()
{
    return {{284.f + 780.f - 122.f, 566.f}, {108.f, 34.f}};
}

sf::FloatRect detailsActionRect()
{
    return {{284.f + 780.f - 224.f, 686.f}, {200.f, 48.f}};
}
} // namespace

interactiveMapScreen::interactiveMapScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font)
{
    const char *key = std::getenv("GOTO_MAPTILER_API_KEY");
    _mapApiKey = key ? trim(key) : std::string{};
    _mapKeyMissing = _mapApiKey.empty();
    if (_mapKeyMissing)
        _tileStatusKey = "MapTiler API key is missing. Set GOTO_MAPTILER_API_KEY.";

    loadInventory();
    rebuildVisibleTiles();
}

void interactiveMapScreen::onEnter()
{
    _referenceSwitch.refreshVehicleReservations();
    loadInventory();
    if (_referenceSwitch.hasMapCenter())
    {
        _centerLatitude = _referenceSwitch.mapCenterLatitude();
        _centerLongitude = _referenceSwitch.mapCenterLongitude();
    }
    else if (const auto *active = activeVehicle())
    {
        _centerLatitude = active->latitude;
        _centerLongitude = active->longitude;
    }
    _tilesDirty = true;
    rebuildVisibleTiles();
    requestMissingTiles();
}

void interactiveMapScreen::loadInventory()
{
    _inventoryError.clear();
    _vehicles = loadVehicleSearchInventory(_inventoryError);
}

void interactiveMapScreen::rebuildVisibleTiles()
{
    _visibleTiles.clear();
    double centerX = 0.0, centerY = 0.0;
    latLonToWorldPixels(_centerLatitude, _centerLongitude, _zoom, centerX, centerY);

    const double leftWorld = centerX - MapWidth * 0.5;
    const double topWorld = centerY - MapHeight * 0.5;
    const double rightWorld = centerX + MapWidth * 0.5;
    const double bottomWorld = centerY + MapHeight * 0.5;

    const int maxTile = (1 << _zoom);
    const int minTileX = static_cast<int>(std::floor(leftWorld / TileSize));
    const int maxTileX = static_cast<int>(std::floor(rightWorld / TileSize));
    const int minTileY = std::max(0, static_cast<int>(std::floor(topWorld / TileSize)));
    const int maxTileY = std::min(maxTile - 1, static_cast<int>(std::floor(bottomWorld / TileSize)));

    for (int ty = minTileY; ty <= maxTileY; ++ty)
    {
        for (int tx = minTileX; tx <= maxTileX; ++tx)
        {
            const int wrappedX = ((tx % maxTile) + maxTile) % maxTile;
            const float sx = MapLeft + static_cast<float>(tx * TileSize - leftWorld);
            const float sy = MapTop + static_cast<float>(ty * TileSize - topWorld);
            _visibleTiles.push_back({{_zoom, wrappedX, ty}, {sx, sy}});
        }
    }
}

void interactiveMapScreen::requestMissingTiles()
{
    if (_mapKeyMissing || _tileLoading)
        return;

    std::vector<TileCoordinate> missing;
    for (const auto &vt : _visibleTiles)
    {
        const std::string key = tileKey(vt.request.zoom, vt.request.x, vt.request.y);
        if (!_tileTextures.contains(key) && !_requestedTileKeys.contains(key))
        {
            _requestedTileKeys.insert(key);
            missing.push_back(vt.request);
        }
    }

    if (missing.empty())
    {
        _tilesDirty = false;
        return;
    }

    _tileLoading = true;
    _tileStatusKey = "Loading map tiles...";
    const std::string apiKey = _mapApiKey;

    _tileFuture = std::async(std::launch::async, [missing = std::move(missing), apiKey]()
                             {
                                 constexpr std::size_t WorkerCount = 4;
                                 std::vector<std::future<std::vector<DownloadedTile>>> workers;
                                 for (std::size_t w = 0; w < WorkerCount; ++w)
                                 {
                                     auto batch = makeTileBatch(missing, w, WorkerCount);
                                     if (!batch.empty())
                                     {
                                         workers.push_back(std::async(std::launch::async, [b = std::move(batch), apiKey]()
                                                                      { return downloadTileBatch(b, apiKey); }));
                                     }
                                 }
                                 std::vector<DownloadedTile> combined;
                                 for (auto &wf : workers)
                                 {
                                     auto part = wf.get();
                                     combined.insert(combined.end(),
                                                     std::make_move_iterator(part.begin()),
                                                     std::make_move_iterator(part.end()));
                                 }
                                 return combined;
                             });
}

void interactiveMapScreen::receiveTiles()
{
    if (!_tileLoading || !_tileFuture.valid())
        return;
    if (_tileFuture.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return;

    const auto downloaded = _tileFuture.get();
    _tileLoading = false;
    _tileStatusKey.clear();

    for (const auto &dt : downloaded)
    {
        auto tex = std::make_unique<sf::Texture>();
        if (tex->loadFromMemory(dt.bytes.data(), dt.bytes.size()))
        {
            tex->setSmooth(true);
            _tileTextures[tileKey(dt.coordinate.zoom, dt.coordinate.x, dt.coordinate.y)] = std::move(tex);
        }
    }

    if (_tilesDirty)
        requestMissingTiles();
}

void interactiveMapScreen::changeZoom(int delta)
{
    const int nextZoom = std::clamp(_zoom + delta, 11, 18);
    if (nextZoom == _zoom)
        return;
    _zoom = nextZoom;
    _tilesDirty = true;
    rebuildVisibleTiles();
    requestMissingTiles();
}

void interactiveMapScreen::panByPixels(float dx, float dy)
{
    double cx = 0.0, cy = 0.0;
    latLonToWorldPixels(_centerLatitude, _centerLongitude, _zoom, cx, cy);
    worldPixelsToLatLon(cx - dx, cy - dy, _zoom, _centerLatitude, _centerLongitude);
    _tilesDirty = true;
    rebuildVisibleTiles();
}

void interactiveMapScreen::recenterMap()
{
    if (const auto *active = activeVehicle())
    {
        _centerLatitude = active->latitude;
        _centerLongitude = active->longitude;
    }
    else
    {
        _centerLatitude = 53.9006;
        _centerLongitude = 27.5665;
    }
    _zoom = 16;
    _tilesDirty = true;
    rebuildVisibleTiles();
    requestMissingTiles();
}

sf::Vector2f interactiveMapScreen::vehicleScreenPosition(const VehicleSearchSnapshot &vehicle) const
{
    double cx = 0.0, cy = 0.0, vx = 0.0, vy = 0.0;
    latLonToWorldPixels(_centerLatitude, _centerLongitude, _zoom, cx, cy);
    latLonToWorldPixels(vehicle.latitude, vehicle.longitude, _zoom, vx, vy);
    return {
        MapLeft + MapWidth * 0.5f + static_cast<float>(vx - cx),
        MapTop + MapHeight * 0.5f + static_cast<float>(vy - cy)
    };
}

const VehicleSearchSnapshot *interactiveMapScreen::findVehicle(int id) const
{
    for (const auto &v : _vehicles)
        if (v.id == id)
            return &v;
    return nullptr;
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
    if (const auto *active = activeVehicle())
        if (active->id == vehicle.id)
            return true;
    return vehicle.available && !_referenceSwitch.isVehicleRented(vehicle.id);
}

int interactiveMapScreen::hitTestVehicle(sf::Vector2f position) const
{
    if (!mapRect().contains(position))
        return -1;
    for (auto it = _vehicles.rbegin(); it != _vehicles.rend(); ++it)
    {
        if (!vehicleCanBeShown(*it))
            continue;
        const sf::Vector2f sp = vehicleScreenPosition(*it);
        const float dx = position.x - sp.x;
        const float dy = position.y - sp.y;
        if (dx * dx + dy * dy <= 18.f * 18.f)
            return it->id;
    }
    return -1;
}

void interactiveMapScreen::updateHover(sf::Vector2f position)
{
    _hoveredVehicleId = hitTestVehicle(position);
}

void interactiveMapScreen::handleRentAction()
{
    const VehicleSearchSnapshot *target = findVehicle(_selectedVehicleId);
    if (!target)
        target = findVehicle(_hoveredVehicleId);
    if (!target)
        return;

    if (_referenceSwitch.startRental(*target))
        _selectedVehicleId = target->id;
}

void interactiveMapScreen::handleFinishAction()
{
    const VehicleSearchSnapshot *active = activeVehicle();
    const double rate = active ? active->hourlyRate : 0.0;
    if (_referenceSwitch.finishCurrentRental(rate))
    {
        _selectedVehicleId = -1;
        _referenceSwitch.refreshVehicleReservations();
    }
}

void interactiveMapScreen::update()
{
    syncLanguage();
    receiveTiles();
    if (_tilesDirty && !_tileLoading)
        requestMissingTiles();
}

void interactiveMapScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (const auto *wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        const sf::Vector2f pos = window.mapPixelToCoords(wheel->position);
        if (mapRect().contains(pos))
        {
            changeZoom(wheel->delta > 0.f ? 1 : -1);
            return;
        }
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
        if (mouse->button == sf::Mouse::Button::Left)
        {
            if (zoomInRect().contains(pos))
            {
                changeZoom(1);
                return;
            }
            if (zoomOutRect().contains(pos))
            {
                changeZoom(-1);
                return;
            }
            if (recenterRect().contains(pos))
            {
                recenterMap();
                return;
            }
            if (detailsActionRect().contains(pos))
            {
                const User *user = _referenceSwitch.currentUser();
                if (user && user->history().hasActive())
                    handleFinishAction();
                else if (_selectedVehicleId != -1)
                    handleRentAction();
                return;
            }

            const int hitId = hitTestVehicle(pos);
            if (hitId != -1)
            {
                _selectedVehicleId = hitId;
                return;
            }
        }

        if (mapRect().contains(pos) &&
            (mouse->button == sf::Mouse::Button::Left ||
             mouse->button == sf::Mouse::Button::Middle ||
             mouse->button == sf::Mouse::Button::Right))
        {
            _dragging = true;
            _dragButton = mouse->button;
            _lastMousePosition = pos;
            return;
        }
    }

    if (const auto *moved = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f pos = window.mapPixelToCoords(moved->position);
        if (_dragging)
        {
            panByPixels(pos.x - _lastMousePosition.x, pos.y - _lastMousePosition.y);
            _lastMousePosition = pos;
            return;
        }
        updateHover(pos);
    }

    if (const auto *released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (_dragging && released->button == _dragButton)
        {
            _dragging = false;
            requestMissingTiles();
        }
    }

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Equal || key->code == sf::Keyboard::Key::Add)
            changeZoom(1);
        else if (key->code == sf::Keyboard::Key::Hyphen || key->code == sf::Keyboard::Key::Subtract)
            changeZoom(-1);
    }

    handleButtonsEvent(event, window);
}

void interactiveMapScreen::drawVehicleMarker(sf::RenderWindow &window, const VehicleSearchSnapshot &vehicle,
                                             bool hovered, bool selected, bool isActiveRental) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const sf::Vector2f pos = vehicleScreenPosition(vehicle);
    if (!mapRect().contains(pos))
        return;

    const sf::Color pinColor = isActiveRental ? colors.success : colors.accent;

    if (hovered || selected || isActiveRental)
    {
        sf::CircleShape halo(20.f);
        halo.setPosition({pos.x - 20.f, pos.y - 20.f});
        sf::Color h = pinColor;
        h.a = 65;
        halo.setFillColor(h);
        window.draw(halo);
    }

    sf::CircleShape outer(12.f);
    outer.setPosition({pos.x - 12.f, pos.y - 12.f});
    outer.setFillColor(pinColor);
    outer.setOutlineThickness(2.5f);
    outer.setOutlineColor(sf::Color::White);
    window.draw(outer);

    sf::CircleShape inner(4.f);
    inner.setPosition({pos.x - 4.f, pos.y - 4.f});
    inner.setFillColor(sf::Color::White);
    window.draw(inner);

    if (hovered || selected || isActiveRental)
    {
        sf::Text tag(_font, uiTheme::utf8(vehicle.model), 12);
        tag.setStyle(sf::Text::Bold);
        const sf::FloatRect tb = tag.getLocalBounds();
        const sf::Vector2f pillSize{tb.size.x + 18.f, 24.f};
        const sf::Vector2f pillPos{pos.x - pillSize.x * 0.5f, pos.y - 40.f};

        roundedRectangle pill(pillSize, 10.f);
        pill.setPosition(pillPos);
        pill.setFillColor(colors.card);
        pill.setOutlineThickness(1.f);
        pill.setOutlineColor(pinColor);
        window.draw(pill);

        tag.setFillColor(colors.text);
        uiTheme::centerTextInRect(tag, {pillPos, pillSize});
        window.draw(tag);
    }
}

void interactiveMapScreen::drawMap(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const sf::View prevView = window.getView();
    const sf::FloatRect uiVp = prevView.getViewport();

    sf::View mapView(sf::FloatRect({MapLeft, MapTop}, {MapWidth, MapHeight}));
    mapView.setViewport(sf::FloatRect(
        {uiVp.position.x + uiVp.size.x * (MapLeft / uiTheme::ViewWidth),
         uiVp.position.y + uiVp.size.y * (MapTop / uiTheme::ViewHeight)},
        {uiVp.size.x * (MapWidth / uiTheme::ViewWidth),
         uiVp.size.y * (MapHeight / uiTheme::ViewHeight)}));
    window.setView(mapView);

    // Subtle map background & grid fallback
    sf::RectangleShape bg({MapWidth, MapHeight});
    bg.setPosition({MapLeft, MapTop});
    bg.setFillColor(colors.cardRaised);
    window.draw(bg);

    for (float gx = MapLeft; gx < MapLeft + MapWidth; gx += 48.f)
    {
        sf::RectangleShape line({1.f, MapHeight});
        line.setPosition({gx, MapTop});
        line.setFillColor(colors.border);
        window.draw(line);
    }
    for (float gy = MapTop; gy < MapTop + MapHeight; gy += 48.f)
    {
        sf::RectangleShape line({MapWidth, 1.f});
        line.setPosition({MapLeft, gy});
        line.setFillColor(colors.border);
        window.draw(line);
    }

    // Draw downloaded MapTiler tiles
    for (const auto &vt : _visibleTiles)
    {
        const auto it = _tileTextures.find(tileKey(vt.request.zoom, vt.request.x, vt.request.y));
        if (it != _tileTextures.end() && it->second)
        {
            sf::Sprite sprite(*it->second);
            sprite.setPosition(vt.position);
            window.draw(sprite);
        }
    }

    // Draw vehicle markers
    const VehicleSearchSnapshot *active = activeVehicle();
    for (const auto &v : _vehicles)
    {
        if (!vehicleCanBeShown(v))
            continue;
        const bool isActive = active && active->id == v.id;
        drawVehicleMarker(window, v, _hoveredVehicleId == v.id, _selectedVehicleId == v.id, isActive);
    }

    window.setView(prevView);
}

void interactiveMapScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    drawSidebar(window, _font, STATEWIN::INTERACTIVE_MAP);
    drawHeader(window, _font, "Interactive map", "Drag to pan, scroll to zoom, click a car to rent");

    // 1. Map Frame
    uiTheme::drawShadowedCard(window, {MapLeft, MapTop}, {MapWidth, MapHeight}, 18.f,
                              colors.card, colors.border, 1.5f, colors.shadow);
    drawMap(window);

    // Crisp outer border over map edges
    roundedRectangle frameBorder({MapWidth, MapHeight}, 18.f);
    frameBorder.setPosition({MapLeft, MapTop});
    frameBorder.setFillColor(sf::Color::Transparent);
    frameBorder.setOutlineThickness(1.5f);
    frameBorder.setOutlineColor(colors.border);
    window.draw(frameBorder);

    // Floating zoom controls
    auto drawMapBtn = [&](sf::FloatRect rect, const sf::String &label, unsigned int sz)
    {
        const bool hovered = rect.contains(mouse);
        roundedRectangle btn(rect.size, 10.f);
        btn.setPosition(rect.position);
        btn.setFillColor(hovered ? colors.accentSoft : colors.card);
        btn.setOutlineThickness(1.f);
        btn.setOutlineColor(hovered ? colors.accent : colors.border);
        window.draw(btn);

        sf::Text txt(_font, label, sz);
        txt.setStyle(sf::Text::Bold);
        txt.setFillColor(hovered ? colors.accent : colors.text);
        uiTheme::centerTextInRect(txt, rect);
        window.draw(txt);
    };

    drawMapBtn(zoomInRect(), "+", 20);
    drawMapBtn(zoomOutRect(), "-", 22);
    drawMapBtn(recenterRect(), localizedString(lang, "Recenter"), 12);

    // Floating zoom & attribution pills
    uiTheme::drawPill(window, _font, {MapLeft + 14.f, MapTop + 14.f},
                      std::to_string(_zoom) + "x", 12, colors.card, colors.text);

    if (!_tileStatusKey.empty())
    {
        uiTheme::drawPill(window, _font, {MapLeft + 74.f, MapTop + 14.f},
                          localizedString(lang, _tileStatusKey), 12, colors.warningSoft, colors.warning);
    }

    uiTheme::drawPill(window, _font, {MapLeft + 14.f, MapTop + MapHeight - 40.f},
                      "© MapTiler · © OpenStreetMap", 11, colors.card, colors.muted, 10.f, 4.f);

    // 2. Bottom Vehicle Details Panel
    const sf::Vector2f panelPos{MapLeft, 634.f};
    const sf::Vector2f panelSize{MapWidth, 152.f};
    uiTheme::drawShadowedCard(window, panelPos, panelSize, 18.f, colors.card, colors.border, 1.f, colors.shadow);

    const User *user = _referenceSwitch.currentUser();
    const RentalRecord *activeRec = user ? user->history().current() : nullptr;
    const VehicleSearchSnapshot *activeCar = activeVehicle();
    const VehicleSearchSnapshot *selectedCar = findVehicle(_selectedVehicleId);

    if (activeRec)
    {
        const std::time_t now = std::time(nullptr);
        const double secs = std::max(60.0, std::difftime(now, activeRec->start));
        const int mins = static_cast<int>(std::ceil(secs / 60.0));
        const double rate = activeCar ? activeCar->hourlyRate : 0.0;
        const double estCost = std::round((rate * static_cast<double>(mins) / 60.0) * 100.0) / 100.0;

        uiTheme::drawPill(window, _font, {panelPos.x + 24.f, panelPos.y + 20.f},
                          localizedString(lang, "Active rental"), 12, colors.successSoft, colors.success);

        const std::string carTitle = activeCar
                                         ? (activeCar->model + "  ·  " + activeCar->plate)
                                         : (localizedText(lang, "Vehicle #") + std::to_string(activeRec->vehicleId));
        sf::Text nameTxt(_font, uiTheme::utf8(carTitle), 20);
        nameTxt.setStyle(sf::Text::Bold);
        nameTxt.setFillColor(colors.text);
        nameTxt.setPosition({panelPos.x + 24.f, panelPos.y + 54.f});
        window.draw(nameTxt);

        std::ostringstream meta;
        meta << mins << " " << localizedText(lang, "min");
        if (rate > 0.0)
            meta << "   ·   " << localizedText(lang, "Est. cost: ") << std::fixed << std::setprecision(2) << estCost << " BYN";
        sf::Text metaTxt(_font, uiTheme::utf8(meta.str()), 14);
        metaTxt.setFillColor(colors.muted);
        metaTxt.setPosition({panelPos.x + 24.f, panelPos.y + 88.f});
        window.draw(metaTxt);

        const sf::FloatRect actR = detailsActionRect();
        const bool actHover = actR.contains(mouse);
        roundedRectangle btn(actR.size, 12.f);
        btn.setPosition(actR.position);
        btn.setFillColor(actHover ? colors.danger : colors.dangerSoft);
        btn.setOutlineThickness(1.2f);
        btn.setOutlineColor(colors.danger);
        window.draw(btn);

        sf::Text btnTxt(_font, localizedString(lang, "Finish rental"), 15);
        btnTxt.setStyle(sf::Text::Bold);
        btnTxt.setFillColor(actHover ? colors.accentText : colors.danger);
        uiTheme::centerTextInRect(btnTxt, actR);
        window.draw(btnTxt);
    }
    else if (selectedCar)
    {
        uiTheme::drawPill(window, _font, {panelPos.x + 24.f, panelPos.y + 20.f},
                          localizedString(lang, "Available"), 12, colors.accentSoft, colors.accent);

        sf::Text nameTxt(_font, uiTheme::utf8(selectedCar->model), 20);
        nameTxt.setStyle(sf::Text::Bold);
        nameTxt.setFillColor(colors.text);
        nameTxt.setPosition({panelPos.x + 24.f, panelPos.y + 54.f});
        window.draw(nameTxt);

        std::ostringstream meta;
        meta << (selectedCar->plate.empty() ? localizedText(lang, "Registration number not specified") : selectedCar->plate);
        if (selectedCar->hourlyRate > 0.0)
            meta << "   ·   " << std::fixed << std::setprecision(2) << selectedCar->hourlyRate << " BYN/h";
        sf::Text metaTxt(_font, uiTheme::utf8(meta.str()), 14);
        metaTxt.setFillColor(colors.muted);
        metaTxt.setPosition({panelPos.x + 24.f, panelPos.y + 88.f});
        window.draw(metaTxt);

        const sf::FloatRect actR = detailsActionRect();
        const bool actHover = actR.contains(mouse);
        roundedRectangle btn(actR.size, 12.f);
        btn.setPosition(actR.position);
        btn.setFillColor(actHover ? colors.accentHover : colors.accent);
        window.draw(btn);

        sf::Text btnTxt(_font, localizedString(lang, "Rent this car"), 15);
        btnTxt.setStyle(sf::Text::Bold);
        btnTxt.setFillColor(colors.accentText);
        uiTheme::centerTextInRect(btnTxt, actR);
        window.draw(btnTxt);
    }
    else
    {
        sf::Text emptyHead(_font, localizedString(lang, "Tap a car on the map"), 18);
        emptyHead.setStyle(sf::Text::Bold);
        emptyHead.setFillColor(colors.text);
        emptyHead.setPosition({panelPos.x + 24.f, panelPos.y + 38.f});
        window.draw(emptyHead);

        sf::Text emptyDesc(_font, localizedString(lang, "Click any available vehicle marker to inspect tariff and start a trip."), 14);
        emptyDesc.setFillColor(colors.muted);
        emptyDesc.setPosition({panelPos.x + 24.f, panelPos.y + 72.f});
        window.draw(emptyDesc);
    }
}
