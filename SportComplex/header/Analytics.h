#pragma once
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "Coach.h"
#include "Collection.h"
#include "Facility.h"

namespace analytics {

    struct TransparentStringHash {
        using is_transparent = void;

        std::size_t operator()(std::string_view sv) const noexcept {
            return std::hash<std::string_view>{}(sv);
        }

        std::size_t operator()(const std::string& s) const noexcept {
            return std::hash<std::string_view>{}(s);
        }

        std::size_t operator()(const char* s) const noexcept {
            return std::hash<std::string_view>{}(s);
        }
    };

    using Halls = Collection<std::unique_ptr<Facility>>;

    struct CoachEntry {
        std::string facility;
        const Coach* coach;
    };

    enum class SortKey { Name, Capacity, DailyCapacity, Type };

    struct FacilityFilter {
        std::optional<std::string> type;
        std::optional<int> minCapacity;
        std::optional<std::string> sport;
        std::optional<std::string> namePart;
    };

    struct Statistics {
        std::size_t facilities = 0;
        std::size_t coaches = 0;
        std::size_t athletes = 0;
        std::size_t fullGroups = 0;
        int totalCapacity = 0;
        int totalDailyCapacity = 0;
        double averageCapacity = 0.0;
        double averageGroupFill = 0.0;
        const Facility* smallest = nullptr;
        const Facility* largest = nullptr;
    };

    std::vector<const Facility*> sort_facilities(const Halls& halls, SortKey key, bool ascending);
    std::vector<const Facility*> find_facilities(const Halls& halls, const FacilityFilter& filter);
    void sort_halls(Halls& halls, SortKey key, bool ascending);
    const Facility* find_extreme(const Halls& halls, SortKey key, bool wantMax);
    std::vector<CoachEntry> all_coaches(const Halls& halls);
    std::map<std::string, std::vector<const Facility*>, std::less<>> group_by_type(const Halls& halls);
    std::map<std::string, std::vector<CoachEntry>, std::less<>> group_coaches_by_sport(const Halls& halls);
    std::unordered_map<std::string, std::size_t, TransparentStringHash, std::equal_to<>> sport_popularity(const Halls& halls);
    std::set<std::string, std::less<>> distinct_sports(const Halls& halls);
    Statistics calculate_statistics(const Halls& halls);
    std::string_view sort_key_name(SortKey key);
}