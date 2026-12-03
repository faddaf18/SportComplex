#include "Analytics.h"
#include <algorithm>
#include <iterator>
#include <numeric>

namespace analytics {

    namespace {
        std::vector<const Facility*> snapshot(const Halls& halls) {
            std::vector<const Facility*> result;
            result.reserve(halls.get_size());
            std::transform(halls.begin(), halls.end(), std::back_inserter(result),
                [](const std::unique_ptr<Facility>& hall) { return hall.get(); });
            return result;
        }

        bool facility_less(const Facility& a, const Facility& b, SortKey key) {
            switch (key) {
            case SortKey::Capacity:
                return a.get_capacity() < b.get_capacity();
            case SortKey::DailyCapacity:
                return a.calculate_max_daily_capacity() < b.calculate_max_daily_capacity();
            case SortKey::Type:
                return a.get_type_name() < b.get_type_name();
            default:
                return a.get_name() < b.get_name();
            }
        }
    }

    std::string_view sort_key_name(SortKey key) {
        switch (key) {
        case SortKey::Capacity: return "capacity";
        case SortKey::DailyCapacity: return "max daily capacity";
        case SortKey::Type: return "type";
        default: return "name";
        }
    }

    namespace {
        bool comes_first(const Facility& a, const Facility& b, SortKey key, bool ascending) {
            if (facility_less(a, b, key)) return ascending;
            if (facility_less(b, a, key)) return !ascending;
            return a.get_name() < b.get_name();
        }
    }

    std::vector<const Facility*> sort_facilities(const Halls& halls, SortKey key, bool ascending) {
        std::vector<const Facility*> result = snapshot(halls);
        std::sort(result.begin(), result.end(), [key, ascending](const Facility* a, const Facility* b) {
            return comes_first(*a, *b, key, ascending);
            });
        return result;
    }

    void sort_halls(Halls& halls, SortKey key, bool ascending) {
        halls.sort([key, ascending](const std::unique_ptr<Facility>& a, const std::unique_ptr<Facility>& b) {
            return comes_first(*a, *b, key, ascending);
            });
    }

    std::vector<const Facility*> find_facilities(const Halls& halls, const FacilityFilter& filter) {
        const std::vector<const Facility*> all = snapshot(halls);
        std::vector<const Facility*> result;
        std::copy_if(all.begin(), all.end(), std::back_inserter(result), [&filter](const Facility* f) {
            if (filter.type && f->get_type_name() != *filter.type) return false;
            if (filter.minCapacity && f->get_capacity() < *filter.minCapacity) return false;
            if (filter.sport && !f->has_sport(*filter.sport)) return false;
            if (filter.namePart && f->get_name().find(*filter.namePart) == std::string::npos) return false;
            return true;
            });
        return result;
    }

    const Facility* find_extreme(const Halls& halls, SortKey key, bool wantMax) {
        const std::vector<const Facility*> all = snapshot(halls);
        if (all.empty()) return nullptr;
        auto less = [key](const Facility* a, const Facility* b) { return facility_less(*a, *b, key); };
        return wantMax ? *std::max_element(all.begin(), all.end(), less)
            : *std::min_element(all.begin(), all.end(), less);
    }

    std::vector<CoachEntry> all_coaches(const Halls& halls) {
        std::vector<CoachEntry> result;
        std::for_each(halls.begin(), halls.end(), [&result](const std::unique_ptr<Facility>& hall) {
            for (const auto& entry : hall->get_coaches()) {
                result.push_back({ hall->get_name(), &entry.second });
            }
            });
        return result;
    }

    std::map<std::string, std::vector<const Facility*>> group_by_type(const Halls& halls) {
        std::map<std::string, std::vector<const Facility*>> groups;
        std::for_each(halls.begin(), halls.end(), [&groups](const std::unique_ptr<Facility>& hall) {
            groups[std::string(hall->get_type_name())].push_back(hall.get());
            });
        return groups;
    }

    std::map<std::string, std::vector<CoachEntry>> group_coaches_by_sport(const Halls& halls) {
        std::map<std::string, std::vector<CoachEntry>> groups;
        for (const CoachEntry& entry : all_coaches(halls)) {
            groups[std::string(entry.coach->get_sport())].push_back(entry);
        }
        return groups;
    }

    std::unordered_map<std::string, std::size_t> sport_popularity(const Halls& halls) {
        std::unordered_map<std::string, std::size_t> popularity;
        std::for_each(halls.begin(), halls.end(), [&popularity](const std::unique_ptr<Facility>& hall) {
            for (const auto& sport : hall->get_sports()) {
                ++popularity[sport];
            }
            });
        return popularity;
    }

    std::set<std::string> distinct_sports(const Halls& halls) {
        std::set<std::string> sports;
        std::for_each(halls.begin(), halls.end(), [&sports](const std::unique_ptr<Facility>& hall) {
            sports.insert(hall->get_sports().begin(), hall->get_sports().end());
            });
        return sports;
    }

    Statistics calculate_statistics(const Halls& halls) {
        Statistics stats;
        const std::vector<const Facility*> all = snapshot(halls);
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
