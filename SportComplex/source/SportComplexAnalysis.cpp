#include "Analytics.h"
#include "Input.h"
#include "SportComplex.h"
#include "exceptions/InvalidDataException.h"
#include <algorithm>
#include <format>
#include <iostream>
#include <iterator>
#include <numeric>

using input::read_int;
using input::read_line;

namespace analysis_detail {
    void print_facility_line(std::size_t number, const Facility& f) {
        std::cout << std::format("{}. {} ({}) | capacity {} | per day {}\n", number, f.get_name(),
            f.get_type_name(), f.get_capacity(), f.calculate_max_daily_capacity());
    }

    void print_facilities(const std::vector<const Facility*>& facilities) {
        std::size_t number = 0;
        std::for_each(facilities.begin(), facilities.end(), [&number](const Facility* f) {
            print_facility_line(++number, *f);
            });
    }

    std::string join_names(const std::vector<const Facility*>& facilities) {
        std::string joined;
        for (const Facility* f : facilities) {
            joined += (joined.empty() ? "" : ", ") + f->get_name();
        }
        return joined;
    }
}

void SportComplex::sort_facilities_menu() {
    try {
        if (halls.empty()) {
            std::cout << "No facilities in the complex.\n";
            return;
        }
        std::cout << "Sort by:\n1. Name\n2. Capacity\n3. Max daily capacity\n4. Type\n";
        const int keyChoice = read_int("Choice: ", "sort key");
        if (keyChoice < 1 || keyChoice > 4) {
            throw InvalidDataException("sort key", std::format("choose 1-4 (got {})", keyChoice));
        }
        const int order = read_int("Order (1 - ascending, 2 - descending): ", "sort order");
        if (order != 1 && order != 2) {
            throw InvalidDataException("sort order", std::format("choose 1 or 2 (got {})", order));
        }
        const auto key = static_cast<analytics::SortKey>(keyChoice - 1);
        analytics::sort_halls(halls, key, order == 1);
        const std::string_view direction = (order == 1) ? "ascending" : "descending";
        std::cout << std::format("\nFacilities sorted by {} ({}) and stored in this order:\n",
            analytics::sort_key_name(key), direction);
        std::size_t number = 0;
        std::for_each(halls.begin(), halls.end(), [&number](const std::unique_ptr<Facility>& hall) {
            analysis_detail::print_facility_line(++number, *hall);
            });
        log_event(std::format("Facilities sorted by {} ({})", analytics::sort_key_name(key), direction));
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nThe sorting was not performed, the order of facilities is unchanged.\n", e.what());
    }
}

void SportComplex::min_max_menu() const {
    try {
        if (halls.empty()) {
            std::cout << "No facilities in the complex.\n";
            return;
        }
        std::cout << "Find the smallest and the largest value of:\n1. Facility capacity\n"
            "2. Facility max daily capacity\n3. Coach current group size\n4. Coach max group size\n";
        const int choice = read_int("Choice: ", "characteristic");
        if (choice == 1 || choice == 2) {
            const auto key = (choice == 1) ? analytics::SortKey::Capacity : analytics::SortKey::DailyCapacity;
            const Facility* smallest = analytics::find_extreme(halls, key, false);
            const Facility* largest = analytics::find_extreme(halls, key, true);
            std::cout << std::format("Minimum ({}):\n", analytics::sort_key_name(key));
            analysis_detail::print_facility_line(1, *smallest);
            std::cout << std::format("Maximum ({}):\n", analytics::sort_key_name(key));
            analysis_detail::print_facility_line(1, *largest);
        }
        else if (choice == 3 || choice == 4) {
            const std::vector<analytics::CoachEntry> coaches = analytics::all_coaches(halls);
            if (coaches.empty()) {
                std::cout << "No coaches in the complex.\n";
                return;
            }
            auto value = [choice](const analytics::CoachEntry& e) {
                return choice == 3 ? e.coach->get_current_group_size() : e.coach->get_max_group_size();
                };
            const auto [smallest, largest] = std::minmax_element(coaches.begin(), coaches.end(),
                [&value](const analytics::CoachEntry& a, const analytics::CoachEntry& b) { return value(a) < value(b); });
            std::cout << "Minimum: " << *smallest->coach << std::format(" | facility {}\n", smallest->facility);
            std::cout << "Maximum: " << *largest->coach << std::format(" | facility {}\n", largest->facility);
        }
        else {
            throw InvalidDataException("characteristic", std::format("choose 1-4 (got {})", choice));
        }
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nMinimum and maximum were not calculated.\n", e.what());
    }
}

void SportComplex::group_menu() const {
    try {
        if (halls.empty()) {
            std::cout << "No facilities in the complex.\n";
            return;
        }
        std::cout << "Group / classify:\n1. Facilities by type\n2. Coaches by sport\n"
            "3. Sports by number of facilities\n4. Distinct sports of the complex\n";
        const int choice = read_int("Choice: ", "grouping");
        if (choice == 1) {
            for (const auto& [type, members] : analytics::group_by_type(halls)) {
                std::cout << std::format("{} ({}): {}\n", type, members.size(), analysis_detail::join_names(members));
            }
        }
        else if (choice == 2) {
            const auto groups = analytics::group_coaches_by_sport(halls);
            if (groups.empty()) std::cout << "No coaches in the complex.\n";
            for (const auto& [sport, members] : groups) {
                std::cout << std::format("{} ({}):\n", sport, members.size());
                std::for_each(members.begin(), members.end(), [](const analytics::CoachEntry& e) {
                    std::cout << std::format("  {} - {}\n", e.coach->get_last_name(), e.facility);
                    });
            }
        }
        else if (choice == 3) {
            const auto popularity = analytics::sport_popularity(halls);
            std::vector<std::pair<std::string, std::size_t>> ranking(popularity.begin(), popularity.end());
            std::sort(ranking.begin(), ranking.end(), [](const auto& a, const auto& b) {
                return a.second != b.second ? a.second > b.second : a.first < b.first;
                });
            if (ranking.empty()) std::cout << "No sports in the complex.\n";
            for (const auto& [sport, count] : ranking) {
                std::cout << std::format("{}: {} facilities\n", sport, count);
            }
        }
        else if (choice == 4) {
            const auto sports = analytics::distinct_sports(halls);
            std::cout << std::format("Distinct sports ({}):\n", sports.size());
            std::copy(sports.begin(), sports.end(), std::ostream_iterator<std::string>(std::cout, "\n"));
        }
        else {
            throw InvalidDataException("grouping", std::format("choose 1-4 (got {})", choice));
        }
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nNo grouping was shown.\n", e.what());
    }
}

void SportComplex::advanced_search_menu() const {
    try {
        if (halls.empty()) {
            std::cout << "No facilities in the complex.\n";
            return;
        }
        std::cout << "Enter the criteria you need; skip a criterion to ignore it.\n";
        analytics::FacilityFilter filter;

        const int type = read_int("Type (0 - any, 1 - Gym, 2 - Swimming Pool, 3 - Stadium): ", "facility type");
        if (type < 0 || type > 3) {
            throw InvalidDataException("facility type", std::format("choose 0-3 (got {})", type));
        }
        if (type != 0) {
            static const std::vector<std::string> names = { "Gym", "Swimming Pool", "Stadium" };
            filter.type = names[static_cast<std::size_t>(type - 1)];
        }
        const int minCapacity = read_int("Minimum capacity (0 - any): ", "minimum capacity");
        if (minCapacity < 0) {
            throw InvalidDataException("minimum capacity", std::format("must not be negative (got {})", minCapacity));
        }
        if (minCapacity > 0) filter.minCapacity = minCapacity;

        if (const std::string sport = read_line("Sport (empty - any): ", "sport"); !sport.empty()) {
            filter.sport = sport;
            const auto known = analytics::distinct_sports(halls);
            if (!known.contains(sport)) {
                std::cout << std::format("Note: no facility offers '{}' now.\n", sport);
            }
        }
        if (const std::string namePart = read_line("Part of the name (empty - any): ", "name"); !namePart.empty()) {
            filter.namePart = namePart;
        }

        const auto found = analytics::find_facilities(halls, filter);
        if (found.empty()) {
            std::cout << "Nothing found.\n";
            return;
        }
        std::cout << std::format("\nFound facilities: {}\n", found.size());
        analysis_detail::print_facilities(found);
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nThe multi-criteria search was not performed.\n", e.what());
    }
}

void SportComplex::detailed_statistics_menu() const {
    if (halls.empty()) {
        std::cout << "No facilities in the complex.\n";
        return;
    }
    const analytics::Statistics stats = analytics::calculate_statistics(halls);
    std::cout << std::format("\n=== DETAILED STATISTICS ('{}') ===\n", complexName);
    std::cout << std::format("Facilities: {}\nTotal capacity: {}\nAverage capacity: {:.1f}\nTotal max daily capacity: {}\n",
        stats.facilities, stats.totalCapacity, stats.averageCapacity, stats.totalDailyCapacity);
    std::cout << std::format("Smallest facility: {}\nLargest facility: {}\n", stats.smallest->get_name(), stats.largest->get_name());
    std::cout << std::format("Coaches: {}\nAthletes enrolled: {}\nFull groups: {}\nAverage group fill: {:.1f}%\n",
        stats.coaches, stats.athletes, stats.fullGroups, stats.averageGroupFill);

    std::vector<std::string> types;
    std::transform(halls.begin(), halls.end(), std::back_inserter(types), [](const std::unique_ptr<Facility>& hall) {
        return std::string(hall->get_type_name());
        });
    std::cout << std::format("Gyms: {}, Swimming pools: {}, Stadiums: {}\n",
        std::count(types.begin(), types.end(), "Gym"),
        std::count(types.begin(), types.end(), "Swimming Pool"),
        std::count(types.begin(), types.end(), "Stadium"));
    std::cout << std::format("Facilities with capacity above average: {}\n",
        std::count_if(halls.begin(), halls.end(), [&stats](const std::unique_ptr<Facility>& hall) {
            return hall->get_capacity() > stats.averageCapacity;
            }));
}

void SportComplex::recent_events_menu() const {
    const auto& recent = journal.get_recent();
    if (recent.empty()) {
        std::cout << "No events were recorded during this session yet.\n";
        return;
    }
    std::cout << std::format("\n=== Last {} events of this session ===\n", recent.size());
    std::copy(recent.begin(), recent.end(), std::ostream_iterator<std::string>(std::cout, "\n"));
}