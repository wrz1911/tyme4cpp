#include <cmath>
#include <cstdio>
#include <expected>
#include <string>

#include "tyme/time/local_time.h"

namespace {

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

}  // namespace

int main() {
    int failures = 0;
    {
        using tyme::time::CivilDateTime;
        using tyme::time::LocalTimeAmbiguity;
        using tyme::time::LocalTimeConversion;
        using tyme::time::LocalTimeGap;
        using tyme::time::LocalTimeOptions;
        using tyme::time::LocalTimeRule;

        const auto same_civil = [](const CivilDateTime& first,
                                   const CivilDateTime& second) {
            return first.year == second.year &&
                   first.month == second.month &&
                   first.day == second.day &&
                   first.hour == second.hour &&
                   first.minute == second.minute &&
                   near(first.second, second.second, 1e-9);
        };
        const auto expect_local_error =
            [](const char* label,
               const std::expected<LocalTimeConversion,
                                   std::string>& result) {
                if (result) {
                    std::fprintf(
                        stderr,
                        "%s: expected an error\n", label);
                    return 1;
                }
                return 0;
            };
        const auto expect_conversion =
            [&](const char* label,
                const std::expected<LocalTimeConversion,
                                    std::string>& result,
                const CivilDateTime& local,
                const CivilDateTime& utc, int offset_minutes,
                bool daylight_saving) {
                if (!result ||
                    !same_civil(result->local, local) ||
                    !same_civil(result->utc, utc) ||
                    result->offset_minutes != offset_minutes ||
                    result->daylight_saving !=
                        daylight_saving) {
                    std::fprintf(
                        stderr,
                        "%s: conversion mismatch\n", label);
                    return 1;
                }
                return 0;
            };

        LocalTimeRule fixed{};
        fixed.standard_offset_minutes = 330;
        const CivilDateTime fixed_local{
            2024, 6, 15, 12, 30, 15.5};
        const CivilDateTime fixed_utc{
            2024, 6, 15, 7, 0, 15.5};
        failures += expect_conversion(
            "local fixed offset",
            tyme::time::local_time_to_utc(fixed_local, fixed),
            fixed_local, fixed_utc, 330, false);
        failures += expect_conversion(
            "utc fixed offset",
            tyme::time::utc_to_local_time(fixed_utc, fixed),
            fixed_local, fixed_utc, 330, false);
        failures += expect_conversion(
            "local fixed cross day",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 1, 1, 2, 0, 0.0}, fixed),
            CivilDateTime{2024, 1, 1, 2, 0, 0.0},
            CivilDateTime{2023, 12, 31, 20, 30, 0.0}, 330,
            false);
        LocalTimeRule zero{};
        failures += expect_conversion(
            "local 1582 first gregorian day",
            tyme::time::local_time_to_utc(
                CivilDateTime{1582, 10, 15, 0, 0, 0.0}, zero),
            CivilDateTime{1582, 10, 15, 0, 0, 0.0},
            CivilDateTime{1582, 10, 15, 0, 0, 0.0}, 0,
            false);
        failures += expect_conversion(
            "local 1582 last julian day",
            tyme::time::local_time_to_utc(
                CivilDateTime{1582, 10, 4, 23, 59, 59.0},
                zero),
            CivilDateTime{1582, 10, 4, 23, 59, 59.0},
            CivilDateTime{1582, 10, 4, 23, 59, 59.0}, 0,
            false);

        LocalTimeRule us{};
        us.standard_offset_minutes = -300;
        us.daylight_saving = true;
        us.daylight_offset_minutes = -240;
        us.daylight_start = {3, 2, 0, 120};
        us.daylight_end = {11, 1, 0, 120};
        failures += expect_conversion(
            "us before spring",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 1, 59, 0.0}, us),
            CivilDateTime{2024, 3, 10, 1, 59, 0.0},
            CivilDateTime{2024, 3, 10, 6, 59, 0.0}, -300,
            false);
        failures += expect_local_error(
            "us gap reject",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, us));
        LocalTimeOptions gap_options{};
        gap_options.gap = LocalTimeGap::ShiftForward;
        failures += expect_conversion(
            "us gap shift",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, us,
                gap_options),
            CivilDateTime{2024, 3, 10, 3, 30, 0.0},
            CivilDateTime{2024, 3, 10, 7, 30, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us after spring",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 3, 0, 0.0}, us),
            CivilDateTime{2024, 3, 10, 3, 0, 0.0},
            CivilDateTime{2024, 3, 10, 7, 0, 0.0}, -240,
            true);
        failures += expect_local_error(
            "us repeated reject",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us));
        LocalTimeOptions earlier{};
        earlier.ambiguity = LocalTimeAmbiguity::Earlier;
        failures += expect_conversion(
            "us repeated earlier",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us,
                earlier),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 5, 30, 0.0}, -240,
            true);
        LocalTimeOptions later{};
        later.ambiguity = LocalTimeAmbiguity::Later;
        failures += expect_conversion(
            "us repeated later",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us,
                later),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 6, 30, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us after fall",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 2, 0, 0.0}, us),
            CivilDateTime{2024, 11, 3, 2, 0, 0.0},
            CivilDateTime{2024, 11, 3, 7, 0, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us utc before spring",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 3, 10, 6, 59, 0.0}, us),
            CivilDateTime{2024, 3, 10, 1, 59, 0.0},
            CivilDateTime{2024, 3, 10, 6, 59, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us utc after spring",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 3, 10, 7, 0, 0.0}, us),
            CivilDateTime{2024, 3, 10, 3, 0, 0.0},
            CivilDateTime{2024, 3, 10, 7, 0, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us utc fall first",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 11, 3, 5, 30, 0.0}, us),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 5, 30, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us utc fall second",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 11, 3, 6, 30, 0.0}, us),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 6, 30, 0.0}, -300,
            false);

        LocalTimeRule au{};
        au.standard_offset_minutes = 600;
        au.daylight_saving = true;
        au.daylight_offset_minutes = 660;
        au.daylight_start = {10, 1, 0, 120};
        au.daylight_end = {4, 1, 0, 180};
        failures += expect_conversion(
            "au summer local",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 1, 15, 12, 0, 0.0}, au),
            CivilDateTime{2024, 1, 15, 12, 0, 0.0},
            CivilDateTime{2024, 1, 15, 1, 0, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au summer utc",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 1, 15, 12, 0, 0.0}, au),
            CivilDateTime{2024, 1, 15, 23, 0, 0.0},
            CivilDateTime{2024, 1, 15, 12, 0, 0.0}, 660,
            true);
        failures += expect_local_error(
            "au fall repeated reject",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au));
        failures += expect_conversion(
            "au fall earlier",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au,
                earlier),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 15, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au fall later",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au,
                later),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 16, 30, 0.0}, 600,
            false);
        failures += expect_conversion(
            "au after fall",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 3, 0, 0.0}, au),
            CivilDateTime{2024, 4, 7, 3, 0, 0.0},
            CivilDateTime{2024, 4, 6, 17, 0, 0.0}, 600,
            false);
        failures += expect_conversion(
            "au utc before fall",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 4, 6, 15, 30, 0.0}, au),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 15, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au utc after fall",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 4, 6, 16, 30, 0.0}, au),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 16, 30, 0.0}, 600,
            false);
        failures += expect_local_error(
            "au spring gap reject",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 10, 6, 2, 30, 0.0}, au));
        failures += expect_conversion(
            "au spring gap shift",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 10, 6, 2, 30, 0.0}, au,
                gap_options),
            CivilDateTime{2024, 10, 6, 3, 30, 0.0},
            CivilDateTime{2024, 10, 5, 16, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au utc spring",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 10, 5, 16, 0, 0.0}, au),
            CivilDateTime{2024, 10, 6, 3, 0, 0.0},
            CivilDateTime{2024, 10, 5, 16, 0, 0.0}, 660,
            true);

        LocalTimeRule bad = fixed;
        bad.standard_offset_minutes = 841;
        failures += expect_local_error(
            "rule offset upper",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = fixed;
        bad.standard_offset_minutes = -721;
        failures += expect_local_error(
            "rule offset lower",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_offset_minutes = -300;
        failures += expect_local_error(
            "rule daylight not greater",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_start.week = 6;
        failures += expect_local_error(
            "rule week",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_start.weekday = 7;
        failures += expect_local_error(
            "rule weekday",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_end.minute_of_day = 1440;
        failures += expect_local_error(
            "rule minute",
            tyme::time::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_end = bad.daylight_start;
        failures += expect_local_error(
            "rule same switch",
            tyme::time::local_time_to_utc(fixed_local, bad));
        failures += expect_local_error(
            "invalid february day",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 2, 30, 0, 0, 0.0}, fixed));
        failures += expect_local_error(
            "invalid gregorian gap",
            tyme::time::local_time_to_utc(
                CivilDateTime{1582, 10, 10, 0, 0, 0.0}, fixed));
        failures += expect_local_error(
            "invalid leap second",
            tyme::time::local_time_to_utc(
                CivilDateTime{2024, 1, 1, 0, 0, 60.0}, fixed));
        failures += expect_local_error(
            "invalid year zero",
            tyme::time::local_time_to_utc(
                CivilDateTime{0, 1, 1, 0, 0, 0.0}, fixed));
        LocalTimeRule west{};
        west.standard_offset_minutes = -720;
        failures += expect_local_error(
            "conversion beyond year 3000",
            tyme::time::local_time_to_utc(
                CivilDateTime{3000, 12, 31, 23, 0, 0.0},
                west));
        LocalTimeRule east{};
        east.standard_offset_minutes = 840;
        failures += expect_local_error(
            "conversion before year 1",
            tyme::time::local_time_to_utc(
                CivilDateTime{1, 1, 1, 0, 0, 0.0}, east));
        failures += expect_local_error(
            "utc invalid second",
            tyme::time::utc_to_local_time(
                CivilDateTime{2024, 1, 1, 0, 0, 60.0}, fixed));
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d local time test(s) failed\n", failures);
        return 1;
    }
    std::puts("local time tests passed");
    return 0;
}
