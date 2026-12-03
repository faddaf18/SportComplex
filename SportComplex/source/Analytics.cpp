#include "Analytics.h"
#include <algorithm>
#include <iterator>
#include <numeric>

namespace analytics {

    namespace detail {
        std::vector<const Facility*> snapshot(const Halls& halls) {
            std::vector<const Facility*> result;
            result.reserve(halls.get_size());
            std::transform(halls.begin(), halls.end(), std::back_inserter(result),
                [](const std::unique_ptr<Facility>& hall) { return hall.get(); });
            return result;
        }

        bool facility_less(const Facility& first, const Facility& second, SortKey key) {
            using enum SortKey;
            switch (key) {
            case Capacity:
                return first.get_capacity() < second.get_capacity();
            case DailyCapacity:
                return first.calculate_max_daily_capacity() < second.calculate_max_daily_capacity();
            case Type:
                return first.get_type_name() < second.get_type_name();
            default:
                return first.get_name() < second.get_name();
            }
        }

        bool comes_first(const Facility& first, const Facility& second, SortKey key, bool ascending) {
            if (facility_less(first, second, key)) return ascending;
            if (facility_less(second, first, key)) return !ascending;
            return first.get_name() < second.get_name();
        }
    }

    std::string_view sort_key_name(SortKey key) {
        using enum SortKey;
        switch (key) {
        case Capacity: return "capacity";
        case DailyCapacity: return "max daily capacity";
        case Type: return "type";
        default: return "name";
        }
    }

    std::vector<const Facility*> sort_facilities(const Halls& halls, SortKey key, bool ascending) {
        std::vector<const Facility*> result = detail::snapshot(halls);
        std::sort(result.begin(), result.end(), [key, ascending](const Facility* a, const Facility* b) {
            return detail::comes_first(*a, *b, key, ascending);
            });
        return result;
    }

    void sort_halls(Halls& halls, SortKey key, bool ascending) {
        halls.sort([key, ascending](const std::unique_ptr<Facility>& a, const std::unique_ptr<Facility>& b) {
            return detail::comes_first(*a, *b, key, ascending);
            });
    }

    std::vector<const Facility*> find_facilities(const Halls& halls, const FacilityFilter& filter) {
        const std::vector<const Facility*> all = detail::snapshot(halls);
        std::vector<const Facility*> result;
        std::copy_if(all.begin(), all.end(), std::back_inserter(result), [&filter](const Facility* f) {
            if (filter.type.has_value() && f->get_type_name() != *filter.type) return false;
            if (filter.minCapacity.has_value() && f->get_capacity() < *filter.minCapacity) return false;
            if (filter.sport.has_value() && !f->has_sport(*filter.sport)) return false;
            if (filter.namePart.has_value() && f->get_name().find(*filter.namePart) == std::string::npos) return false;
            return true;
            });
        return result;
    }

    const Facility* find_extreme(const Halls& halls, SortKey key, bool wantMax) {
        const std::vector<const Facility*> all = detail::snapshot(halls);
        if (all.empty()) return nullptr;
        auto less = [key](const Facility* a, const Facility* b) { return detail::facility_less(*a, *b, key); };
        return wantMax ? *std::max_element(all.begin(), all.end(), less)
            : *std::min_element(all.begin(), all.end(), less);
    }

    std::vector<CoachEntry> all_coaches(const Halls& halls) {
        std::vector<CoachEntry> result;
        std::for_each(halls.begin(), halls.end(), [&result](const std::unique_ptr<Facility>& hall) {
            for (const auto& [coachKey, coach] : hall->get_coaches()) {
                result.emplace_back(hall->get_name(), &coach);
            }
            });
        return result;
    }

    std::map<std::string, std::vector<const Facility*>, std::less<>> group_by_type(const Halls& halls) {
        std::map<std::string, std::vector<const Facility*>, std::less<>> groups;
        std::for_each(halls.begin(), halls.end(), [&groups](const std::unique_ptr<Facility>& hall) {
            groups[std::string(hall->get_type_name())].push_back(hall.get());
            });
        return groups;
    }

    std::map<std::string, std::vector<CoachEntry>, std::less<>> group_coaches_by_sport(const Halls& halls) {
        std::map<std::string, std::vector<CoachEntry>, std::less<>> groups;
        for (const CoachEntry& entry : all_coaches(halls)) {
            groups[std::string(entry.coach->get_sport())].push_back(entry);
        }
        return groups;
    }

    std::unordered_map<std::string, std::size_t, TransparentStringHash, std::equal_to<>> sport_popularity(const Halls& halls) {
        std::unordered_map<std::string, std::size_t, TransparentStringHash, std::equal_to<>> popularity;
        std::for_each(halls.begin(), halls.end(), [&popularity](const std::unique_ptr<Facility>& hall) {
            for (const auto& sport : hall->get_sports()) {
                ++popularity[sport];
            }
            });
        return popularity;
    }

    std::set<std::string, std::less<>> distinct_sports(const Halls& halls) {
        std::set<std::string, std::less<>> sports;
        std::for_each(halls.begin(), halls.end(), [&sports](const std::unique_ptr<Facility>& hall) {
            sports.insert(hall->get_sports().begin(), hall->get_sports().end());
            });
        return sports;
    }

    Statistics calculate_statistics(const Halls& halls) {
        Statistics stats;
        const std::vector<const Facility*> all = detail::snapshot(halls);
        stats.facilities = all.size();
        stats.totalCapacity = std::accumulate(all.begin(), all.end(), 0,
            [](int sum, const Facility* f) { return sum + f->get_capacity(); });
        stats.totalDailyCapacity = std::accumulate(all.begin(), all.end(), 0,
            [](int sum, const Facility* f) { return sum + f->calculate_max_daily_capacity(); });
        if (!all.empty()) {
            stats.averageCapacity = static_cast<double>(stats.totalCapacity) / static_cast<double>(all.size());
            auto [smallest, largest] = std::minmax_element(all.begin(), all.end(),
                [](const Facility* a, const Facility* b) { return a->get_capacity() < b->get_capacity(); });
            stats.smallest = *smallest;
            stats.largest = *largest;
        }

        const std::vector<CoachEntry> coaches = all_coaches(halls);
        stats.coaches = coaches.size();
        stats.athletes = std::accumulate(coaches.begin(), coaches.end(), std::size_t{ 0 },
            [](std::size_t sum, const CoachEntry& e) { return sum + static_cast<std::size_t>(e.coach->get_current_group_size()); });
        stats.fullGroups = static_cast<std::size_t>(std::count_if(coaches.begin(), coaches.end(),
            [](const CoachEntry& e) { return e.coach->get_current_group_size() == e.coach->get_max_group_size(); }));
        if (!coaches.empty()) {
            const double fillSum = std::accumulate(coaches.begin(), coaches.end(), 0.0,
                [](double sum, const CoachEntry& e) {
                    return sum + static_cast<double>(e.coach->get_current_group_size()) / e.coach->get_max_group_size();
                });
            stats.averageGroupFill = fillSum / static_cast<double>(coaches.size()) * 100.0;
        }
        return stats;
    }
}