#pragma once

#include "VehicleSearchData.hpp"
#include "display.hpp"
#include "roundedRectangle.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/View.hpp>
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
    static constexpr float MapLeft = 28.f;
    static constexpr float MapTop = 148.f;
    static constexpr float MapWidth = 744.f;
    static constexpr float MapHeight = 730.f;
    static constexpr int TileSize = 256;

    const sf::Font &_font;
    sf::Text _title;
    sf::Text _subtitle;
    sf::Text _mapHint;
    sf::Text _attribution;
    sf::Text _zoomLabel;
    sf::Text _statusText;

    roundedRectangle _mapFrame;
    roundedRectangle _detailsPanel;
    roundedRectangle _zoomInButton;
    roundedRectangle _zoomOutButton;
    roundedRectangle _rentButton;
    roundedRectangle _finishButton;
    sf::Text _zoomInText;
    sf::Text _zoomOutText;
    sf::Text _vehicleName;
    sf::Text _vehicleMeta;
    sf::Text _vehicleRate;
    sf::Text _actionText;

    std::vector<VehicleSearchSnapshot> _vehicles;
    std::vector<VisibleTile> _visibleTiles;
    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> _tileTextures;
    std::unordered_set<std::string> _requestedTileKeys;
    std::future<std::vector<DownloadedTile>> _tileFuture;
    std::string _mapApiKey;
    std::string _tileStatusKey;
    bool _tileLoading = false;
    bool _tilesDirty = true;
    bool _mapKeyMissing = false;
    bool _darkTheme = false;
    bool _dragging = false;
    sf::Mouse::Button _dragButton = sf::Mouse::Button::Left;
    bool _finishActionHovered = false;
    bool _rentActionHovered = false;
    int _hoveredVehicleId = -1;
    int _selectedVehicleId = -1;
    int _zoom = 16;
    double _centerLatitude = 53.9006;
    double _centerLongitude = 27.5665;
    sf::Vector2f _lastMousePosition{};
    std::string _screenLanguage;
    std::string _inventoryError;

    void applyLanguage();
    void onEnter();
    void loadInventory();
    void rebuildVisibleTiles();
    void requestMissingTiles();
    void receiveTiles();
    void changeZoom(int delta);
    void panByPixels(float dx, float dy);
    void updateHover(sf::Vector2f position);
    int hitTestVehicle(sf::Vector2f position) const;
    sf::Vector2f vehicleScreenPosition(const VehicleSearchSnapshot &vehicle) const;
    const VehicleSearchSnapshot *findVehicle(int id) const;
    const VehicleSearchSnapshot *activeVehicle() const;
    bool vehicleCanBeShown(const VehicleSearchSnapshot &vehicle) const;
    void updateActionPanel();
    void drawMap(sf::RenderWindow &) const;
    void drawVehicleMarker(sf::RenderWindow &, const VehicleSearchSnapshot &, bool hovered, bool selected) const;
    void handleRentAction();
    void handleFinishAction();

public:
    interactiveMapScreen(referenceSwitch &, const sf::Font &);
    ~interactiveMapScreen() override = default;

    void onEnterScreen() { onEnter(); }
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};
