#pragma once

#include <string>
#include <vector>

// UI-facing snapshot of a vehicle. This is deliberately independent from
// DB/User classes so the map module can provide the same data later.
struct VehicleSearchSnapshot
{
    int id = 0;
    std::string model;
    std::string plate;
    double latitude = 0.0;
    double longitude = 0.0;
    bool available = false;
    double hourlyRate = 0.0; // BYN per hour; zero means tariff is not configured.
};

struct NearbyVehicleResult
{
    VehicleSearchSnapshot vehicle;
    double distanceMeters = 0.0;
};

// Reads the shared vehicle feed from GOTO_VEHICLES_CSV or assets/vehicles.csv.
// Expected columns: id,model,plate,latitude,longitude,available[,hourly_rate_byn]
std::vector<VehicleSearchSnapshot> loadVehicleSearchInventory(std::string &error);

// Great-circle distance on Earth, in meters.
double geographicDistanceMeters(double lat1, double lon1, double lat2, double lon2);

// Returns available vehicles within radiusMeters, nearest first.
std::vector<NearbyVehicleResult> findNearbyVehicles(
    const std::vector<VehicleSearchSnapshot> &vehicles,
    double centerLatitude,
    double centerLongitude,
    double radiusMeters = 200.0);
