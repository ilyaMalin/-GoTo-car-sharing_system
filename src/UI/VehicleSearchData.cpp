#include "VehicleSearchData.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <utility>

namespace
{
    constexpr double EarthRadiusMeters = 6371000.0;
    constexpr double Pi = 3.14159265358979323846;

    std::string trim(std::string value)
    {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return {};
        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    std::vector<std::string> parseCsvLine(const std::string &line)
    {
        std::vector<std::string> fields;
        std::string field;
        bool quoted = false;

        for (std::size_t i = 0; i < line.size(); ++i)
        {
            const char c = line[i];
            if (c == '"')
            {
                if (quoted && i + 1 < line.size() && line[i + 1] == '"')
                {
                    field.push_back('"');
                    ++i;
                }
                else
                {
                    quoted = !quoted;
                }
            }
            else if (c == ',' && !quoted)
            {
                fields.push_back(trim(field));
                field.clear();
            }
            else
            {
                field.push_back(c);
            }
        }

        fields.push_back(trim(field));
        return fields;
    }

    bool parseDouble(const std::string &text, double &value)
    {
        try
        {
            std::size_t consumed = 0;
            value = std::stod(text, &consumed);
            return consumed == text.size() && std::isfinite(value);
        }
        catch (...)
        {
            return false;
        }
    }

    bool parseInt(const std::string &text, int &value)
    {
        try
        {
            std::size_t consumed = 0;
            value = std::stoi(text, &consumed);
            return consumed == text.size();
        }
        catch (...)
        {
            return false;
        }
    }

    bool parseAvailability(const std::string &text)
    {
        std::string value = text;
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c)
                       { return static_cast<char>(std::tolower(c)); });
        return value == "1" || value == "true" || value == "yes" || value == "available";
    }

    double radians(double degrees)
    {
        return degrees * Pi / 180.0;
    }
}

std::vector<VehicleSearchSnapshot> loadVehicleSearchInventory(std::string &error)
{
    error.clear();

    const char *configuredPath = std::getenv("GOTO_VEHICLES_CSV");
    const std::string path = configuredPath && *configuredPath
                                 ? configuredPath
                                 : "assets/vehicles.csv";

    std::ifstream file(path);
    if (!file)
    {
        error = "Vehicle inventory file could not be opened: " + path;
        return {};
    }

    std::vector<VehicleSearchSnapshot> vehicles;
    std::string line;
    std::size_t lineNumber = 0;
    std::size_t invalidRows = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        if (trim(line).empty())
            continue;

        const auto fields = parseCsvLine(line);
        if (lineNumber == 1 && !fields.empty() && fields[0] == "id")
            continue;
        if (fields.size() < 6)
        {
            ++invalidRows;
            continue;
        }

        VehicleSearchSnapshot vehicle;
        if (!parseInt(fields[0], vehicle.id) || vehicle.id <= 0 ||
            !parseDouble(fields[3], vehicle.latitude) ||
            !parseDouble(fields[4], vehicle.longitude) ||
            vehicle.latitude < -90.0 || vehicle.latitude > 90.0 ||
            vehicle.longitude < -180.0 || vehicle.longitude > 180.0 ||
            fields[1].empty())
        {
            ++invalidRows;
            continue;
        }

        vehicle.model = fields[1];
        vehicle.plate = fields[2];
        vehicle.available = parseAvailability(fields[5]);
        if (fields.size() >= 7 && !fields[6].empty())
        {
            if (!parseDouble(fields[6], vehicle.hourlyRate) || vehicle.hourlyRate < 0.0)
            {
                ++invalidRows;
                continue;
            }
        }
        vehicles.push_back(std::move(vehicle));
    }

    if (invalidRows > 0)
    {
        error = "Vehicle inventory contains " + std::to_string(invalidRows) +
                " invalid row(s). Check assets/vehicles.csv.";
    }

    return vehicles;
}

double geographicDistanceMeters(double lat1, double lon1, double lat2, double lon2)
{
    const double dLat = radians(lat2 - lat1);
    const double dLon = radians(lon2 - lon1);
    const double rLat1 = radians(lat1);
    const double rLat2 = radians(lat2);

    const double a = std::sin(dLat / 2.0) * std::sin(dLat / 2.0) +
                     std::cos(rLat1) * std::cos(rLat2) *
                         std::sin(dLon / 2.0) * std::sin(dLon / 2.0);
    const double clamped = std::clamp(a, 0.0, 1.0);
    const double centralAngle = 2.0 * std::atan2(std::sqrt(clamped), std::sqrt(1.0 - clamped));
    return EarthRadiusMeters * centralAngle;
}

std::vector<NearbyVehicleResult> findNearbyVehicles(
    const std::vector<VehicleSearchSnapshot> &vehicles,
    double centerLatitude,
    double centerLongitude,
    double radiusMeters)
{
    std::vector<NearbyVehicleResult> result;
    if (!std::isfinite(centerLatitude) || !std::isfinite(centerLongitude) ||
        centerLatitude < -90.0 || centerLatitude > 90.0 ||
        centerLongitude < -180.0 || centerLongitude > 180.0 || radiusMeters < 0.0)
        return result;

    for (const auto &vehicle : vehicles)
    {
        if (!vehicle.available)
            continue;

        const double distance = geographicDistanceMeters(
            centerLatitude, centerLongitude, vehicle.latitude, vehicle.longitude);
        if (distance <= radiusMeters)
            result.push_back({vehicle, distance});
    }

    std::sort(result.begin(), result.end(), [](const auto &left, const auto &right)
              { return left.distanceMeters < right.distanceMeters; });
    return result;
}
