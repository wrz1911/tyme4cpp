#include <cmath>
#include <cstdio>
#include <expected>
#include <string>

#include "tyme/time/sidereal.h"

namespace {

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

struct OrientationReference {
    const char* label;
    double jd_ut1;
    double jd_tt;
    double gmst_deg;
    double gast_deg;
    double true_obliquity_deg;
};

// 参考值来自公开天文计算（Skyfield/IERS）与 IAU 2000B 章动；与
// qizheng 的 orientation 回归共用同一组值。
constexpr OrientationReference kOrientationReference[] = {
    {"J2000", 2451545.0000041095, 2451545.0007428704,
     280.462105886786333, 280.458555816781654, 23.437676824085482},
    {"2025", 2460889.0000007767, 2460889.0008007409,
     130.349899096039195, 130.350869892797391, 23.438422495570826},
};

}  // namespace

int main() {
    int failures = 0;
    for (const auto& reference : kOrientationReference) {
        const auto orientation =
            tyme::time::earth_orientation(reference.jd_ut1,
                                          reference.jd_tt);
        if (!orientation) {
            std::fprintf(stderr, "%s: %s\n", reference.label,
                         orientation.error().c_str());
            ++failures;
            continue;
        }
        if (!near(orientation->gmst_deg, reference.gmst_deg, 1e-6) ||
            !near(orientation->gast_deg, reference.gast_deg, 1e-6) ||
            !near(orientation->true_obliquity_deg,
                  reference.true_obliquity_deg, 1e-6)) {
            std::fprintf(stderr,
                         "%s orientation mismatch: GMST %.12f, "
                         "GAST %.12f, obliquity %.12f\n",
                         reference.label, orientation->gmst_deg,
                         orientation->gast_deg,
                         orientation->true_obliquity_deg);
            ++failures;
        }
    }

    const auto sample =
        tyme::time::earth_orientation(2460889.0000007767,
                                      2460889.0008007409);
    if (!sample) {
        std::fprintf(stderr, "sample orientation: %s\n",
                     sample.error().c_str());
        return 1;
    }
    double expected_local = std::fmod(sample->gast_deg + 116.4, 360.0);
    if (expected_local < 0.0) {
        expected_local += 360.0;
    }
    const double local = tyme::time::local_apparent_sidereal_time_deg(
        sample->gast_deg, 116.4);
    if (!near(local, expected_local, 1e-12) || local < 0.0 ||
        local >= 360.0) {
        std::fprintf(stderr, "local sidereal mismatch: %.12f\n",
                     local);
        ++failures;
    }
    if (!near(tyme::time::local_apparent_sidereal_time_deg(10.0, -20.0),
              350.0, 1e-12) ||
        !near(tyme::time::local_apparent_sidereal_time_deg(-1.0, 0.0),
              359.0, 1e-12)) {
        std::puts("local sidereal wrap mismatch");
        ++failures;
    }

    if (tyme::time::earth_orientation(std::nan(""), 2451545.0) ||
        tyme::time::earth_orientation(2451545.0, std::nan(""))) {
        std::puts("earth orientation accepted non-finite input");
        ++failures;
    }

    if (failures == 0) {
        std::puts("all sidereal tests passed");
        return 0;
    }
    return 1;
}
