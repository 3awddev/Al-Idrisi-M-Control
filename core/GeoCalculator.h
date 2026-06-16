#pragma once
#include <QtMath>
#include <cmath>

class GeoCalculator {
public:
    static constexpr double EARTH_RADIUS_M = 6371000.0;

    [[nodiscard]] static double toRadians(double degrees)
    {
        return degrees * M_PI / 180.0;
    }

    [[nodiscard]] static double toDegrees(double radians)
    {
        return radians * 180.0 / M_PI;
    }

    [[nodiscard]] static double haversine(double lat1, double lon1,
                                           double lat2, double lon2)
    {
        double dLat = toRadians(lat2 - lat1);
        double dLon = toRadians(lon2 - lon1);
        double a = std::sin(dLat / 2.0) * std::sin(dLat / 2.0)
                 + std::cos(toRadians(lat1)) * std::cos(toRadians(lat2))
                 * std::sin(dLon / 2.0) * std::sin(dLon / 2.0);
        double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
        return EARTH_RADIUS_M * c;
    }

    [[nodiscard]] static double bearing(double lat1, double lon1,
                                         double lat2, double lon2)
    {
        double dLon = toRadians(lon2 - lon1);
        double y = std::sin(dLon) * std::cos(toRadians(lat2));
        double x = std::cos(toRadians(lat1)) * std::sin(toRadians(lat2))
                 - std::sin(toRadians(lat1)) * std::cos(toRadians(lat2)) * std::cos(dLon);
        return std::fmod(toDegrees(std::atan2(y, x)) + 360.0, 360.0);
    }
};
