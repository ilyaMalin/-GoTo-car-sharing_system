#pragma once

#include "VehicleSearchData.hpp"
#include "display.hpp"
#include "roundedRectangle.hpp"

#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Mouse.hpp>

#include <future>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class interactiveMapScreen : public display
{
public:
    struct TileCoordinate
    {
        int zoom = 0;
        int x = 0;
        int y = 0;
    };

    struct VisibleTile
    {
        TileCoordinate request;
        sf::Vector2f position;
    };

    struct DownloadedTile
    {
        TileCoordinate coordinate;
        std::string bytes;
    };

private:
    static constexpr float MapLeft = 284.f;
    static constexpr float MapTop = 108.f;
    static constexpr float MapWidth = 780.f;
    static constexpr float MapHeight = 508.f;
    static constexpr int TileSize = 256;

    const sf::Font &_font;
    std::vector<VehicleSearchSnapshot> _vehicles;
    std::vector<VisibleTile> _visibleTiles;
    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> _tileTextures;
    std::unordered_set<std::string> _requestedTileKeys;
    std::future<std::vector<DownloadedTile>> _tileFuture;

    std::string _mapApiKey;
    std::string _tileStatusKey;
    std::string _inventoryError;
    bool _tileLoading = false;
    bool _tilesDirty = true;
    bool _mapKeyMissing = false;
    bool _dragging = false;
    sf::Mouse::Button _dragButton = sf::Mouse::Button::Left;

    int _hoveredVehicleId = -1;
    int _selectedVehicleId = -1;
    int _zoom = 16;
    double _centerLatitude = 53.9006;
    double _centerLongitude = 27.5665;
    sf::Vector2f _lastMousePosition{};

    void onEnter();
    void loadInventory();
    void rebuildVisibleTiles();
    void requestMissingTiles();
    void receiveTiles();
    void changeZoom(int delta);
    void panByPixels(float dx, float dy);
    void recenterMap();
    void updateHover(sf::Vector2f position);
    int hitTestVehicle(sf::Vector2f position) const;
    sf::Vector2f vehicleScreenPosition(const VehicleSearchSnapshot &vehicle) const;
    const VehicleSearchSnapshot *findVehicle(int id) const;
    const VehicleSearchSnapshot *activeVehicle() const;
    bool vehicleCanBeShown(const VehicleSearchSnapshot &vehicle) const;
    void drawMap(sf::RenderWindow &window) const;
    void drawVehicleMarker(sf::RenderWindow &window, const VehicleSearchSnapshot &vehicle,
                           bool hovered, bool selected, bool isActiveRental) const;
    void handleRentAction();
    void handleFinishAction();

public:
    interactiveMapScreen(referenceSwitch &refSwitch, const sf::Font &font);
    ~interactiveMapScreen() override = default;

    void onEnterScreen() { onEnter(); }
    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
};
