#include "ReportWriter.h"
#include "Analytics.h"
#include "exceptions/FileOpenException.h"
#include "exceptions/FileWriteException.h"
#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <vector>

void ReportWriter::write(const SportComplex& complex, const std::string& path) {
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        throw FileOpenException(path, "writing the report");
    }

    const auto& halls = complex.get_halls();
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const std::string line(70, '=');

    out << line << '\n' << std::format("SPORT COMPLEX REPORT: {}\n", complex.get_name())
        << std::format("Generated: {:%Y-%m-%d %H:%M:%S}\n", now) << line << "\n\n";

    out << std::format("1. FACILITIES ({})\n", halls.get_size());
    out << std::format("{:<3} {:<14} {:<20} {:>9} {:>9}  {}\n", "#", "Type", "Name", "Capacity", "Per day", "Sports");
    std::size_t number = 0;
    for (const Facility* facility : analytics::sort_facilities(halls, analytics::SortKey::Name, true)) {
        std::string sports;
        for (const auto& sport : facility->get_sports()) {
            sports += (sports.empty() ? "" : ", ") + sport;
        }
        out << std::format("{:<3} {:<14} {:<20} {:>9} {:>9}  {}\n", ++number, facility->get_type_name(),
            facility->get_name(), facility->get_capacity(), facility->calculate_max_daily_capacity(),
            sports.empty() ? "-" : sports);
    }

    out << "\n2. COACHES\n";
    std::vector<analytics::CoachEntry> coaches = analytics::all_coaches(halls);
    std::sort(coaches.begin(), coaches.end(), [](const analytics::CoachEntry& a, const analytics::CoachEntry& b) {
        return a.coach->get_current_group_size() > b.coach->get_current_group_size();
        });
    if (coaches.empty()) {
        out << "No coaches.\n";
    }
    else {
        out << std::format("{:<20} {:<14} {:<14} {}\n", "Facility", "Coach", "Sport", "Group");
        std::for_each(coaches.begin(), coaches.end(), [&out](const analytics::CoachEntry& e) {
            out << std::format("{:<20} {:<14} {:<14} {}/{}\n", e.facility, e.coach->get_last_name(),
                e.coach->get_sport(), e.coach->get_current_group_size(), e.coach->get_max_group_size());
            });
    }

    out << "\n3. FACILITIES BY TYPE\n";
    for (const auto& [type, members] : analytics::group_by_type(halls)) {
        out << std::format("{}: {}\n", type, members.size());
    }

    out << "\n4. SPORTS (number of facilities offering the sport)\n";
    auto popularity = analytics::sport_popularity(halls);
    std::vector<std::pair<std::string, std::size_t>> sports(popularity.begin(), popularity.end());
    std::sort(sports.begin(), sports.end(), [](const auto& a, const auto& b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
        });
    for (const auto& [sport, count] : sports) {
        out << std::format("{}: {}\n", sport, count);
    }
    if (sports.empty()) out << "No sports.\n";

    const analytics::Statistics stats = analytics::calculate_statistics(halls);
    out << "\n5. SUMMARY\n";
    out << std::format("Facilities: {}\nTotal capacity: {}\nAverage capacity: {:.1f}\nTotal max daily capacity: {}\n",
        stats.facilities, stats.totalCapacity, stats.averageCapacity, stats.totalDailyCapacity);
    out << std::format("Coaches: {}\nAthletes enrolled: {}\nFull groups: {}\nAverage group fill: {:.1f}%\n",
        stats.coaches, stats.athletes, stats.fullGroups, stats.averageGroupFill);
    out << line << '\n';

    out.flush();
    if (!out) {
        throw FileWriteException(path, "the report was not fully written");
    }
}
