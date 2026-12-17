#include "Facility.h"
#include "Input.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/DuplicateIdException.h"
#include "exceptions/ConstraintViolationException.h"
#include "exceptions/BrokenRelationException.h"
#include "exceptions/InvalidOperationException.h"
#include "exceptions/IndexOutOfRangeException.h"
#include "exceptions/ObjectNotFoundException.h"
#include <algorithm>
#include <format>
#include <iterator>

Facility::Facility(std::string_view n, int cap) : name(n) {
    if (n.empty()) {
        throw InvalidDataException("facility name", "must not be empty");
    }
    set_capacity(cap);
}

void Facility::add_sport(std::string_view sportName) {
    if (sportName.empty()) {
        throw InvalidDataException("sport", "name must not be empty");
    }
    if (has_sport(sportName)) {
        throw DuplicateIdException("Sport", std::string(sportName), std::format("facility '{}'", name));
    }
    if (static_cast<int>(sports.size()) >= SPORTS_COUNT) {
        throw ConstraintViolationException("sports limit",
            std::format("Sports limit reached for facility '{}' (max {}).", name, SPORTS_COUNT));
    }
    sports.emplace(sportName);
}

bool Facility::has_sport(std::string_view sportName) const {
    return sports.contains(sportName);
}

void Facility::remove_sport(std::size_t number) {
    if (number == 0 || number > sports.size()) {
        throw IndexOutOfRangeException("Sport", number, sports.size());
    }
    auto sportIt = std::next(sports.begin(), static_cast<std::ptrdiff_t>(number - 1));
    const std::string sportName = *sportIt;
    if (auto user = std::ranges::find_if(coaches, [&sportName](const auto& entry) {
        return entry.second.get_sport() == sportName;
        }); user != coaches.end()) {
        throw BrokenRelationException(std::format("coach {} works in sport '{}' of facility '{}'.",
            user->second.get_last_name(), sportName, name));
    }
    sports.erase(sportIt);
}

void Facility::clear_sports() {
    if (sports.empty()) {
        throw InvalidOperationException(std::format("facility '{}' has no sports to remove.", name));
    }
    if (!coaches.empty()) {
        throw BrokenRelationException(std::format("facility '{}' still has {} coach(es) linked to its sports.",
            name, coaches.size()));
    }
    sports.clear();
}

const std::string& Facility::get_sport_at(std::size_t number) const {
    if (number == 0 || number > sports.size()) {
        throw IndexOutOfRangeException("Sport", number, sports.size());
    }
    return *std::next(sports.begin(), static_cast<std::ptrdiff_t>(number - 1));
}

void Facility::clear_and_reset_sports() {
    if (!coaches.empty()) {
        throw BrokenRelationException(std::format(
            "facility '{}' has {} coach(es) working in its sports; remove them first (menu item 15).",
            name, coaches.size()));
    }
    int sCount = input::read_int("How many sports will be available (1 to 3)? ", "sports count");
    if (sCount < 1 || sCount > SPORTS_COUNT) {
        throw InvalidDataException("sports count", std::format("must be between 1 and {} (got {})", SPORTS_COUNT, sCount));
    }

    std::set<std::string, std::less<>> newSports;

    for (int i = 0; i < sCount; i++) {
        std::string sport = input::read_line(std::format("Enter sport #{}: ", i + 1), "sport");
        if (sport.empty()) {
            throw InvalidDataException("sport", "name must not be empty");
        }
        if (!newSports.insert(sport).second) {
            throw DuplicateIdException("Sport", sport, "the new sports list");
        }
    }
    for (const auto& [coachKey, coach] : coaches) {
        if (!newSports.contains(coach.get_sport())) {
            throw BrokenRelationException(std::format("coach {} works in sport '{}' which is absent from the new list.",
                coach.get_last_name(), coach.get_sport()));
        }
    }
    sports = std::move(newSports);
}

void Facility::set_capacity(int newCap) {
    if (newCap <= 0) {
        throw InvalidDataException("capacity", std::format("must be greater than 0 (got {})", newCap));
    }
    if (auto tooBig = std::ranges::find_if(coaches, [newCap](const auto& entry) {
        return entry.second.get_max_group_size() > newCap;
        }); tooBig != coaches.end()) {
        throw ConstraintViolationException("capacity",
            std::format("Capacity {} is less than the group size of coach {} ({}).",
                newCap, tooBig->second.get_last_name(), tooBig->second.get_max_group_size()));
    }
    capacity = newCap;
}

void Facility::set_name(std::string_view newName) {
    if (newName.empty()) {
        throw InvalidDataException("facility name", "must not be empty");
    }
    name = newName;
}

void Facility::print_short_info() const {
    std::cout << std::format("Facility: {} ({}) | Capacity: {} people\n", name, get_type_name(), capacity);
}

void Facility::add_coach(std::string_view lastName, std::string_view sport, int maxGroup) {
    add_coach(Coach(lastName, sport, maxGroup));
    std::cout << std::format("-> SUCCESS: Coach {} ({}) added to {}.\n", lastName, sport, name);
}

void Facility::add_coach(Coach coach) {
    const std::string lastName(coach.get_last_name());
    if (coaches.contains(lastName)) {
        throw DuplicateIdException("Coach", lastName, std::format("facility '{}'", name));
    }
    if (!has_sport(coach.get_sport())) {
        throw BrokenRelationException(std::format("facility '{}' does not support sport '{}', so coach {} cannot be linked to it.",
            name, coach.get_sport(), lastName));
    }
    if (coach.get_max_group_size() > capacity) {
        throw ConstraintViolationException("facility capacity",
            std::format("Coach group size ({}) exceeds facility capacity ({}).", coach.get_max_group_size(), capacity));
    }
    coaches.try_emplace(lastName, std::move(coach));
}

void Facility::enroll_to_coach(std::string_view coachLastName, int people) {
    auto it = coaches.find(coachLastName);
    if (it == coaches.end()) {
        throw ObjectNotFoundException("Coach", std::string(coachLastName), std::format("facility '{}'", name));
    }
    Coach& coach = it->second;
    coach.enroll(people);
    std::cout << std::format("-> SUCCESS: Enrolled {} athletes to coach {}. Group status: {}/{}.\n",
        people, coachLastName, coach.get_current_group_size(), coach.get_max_group_size());
}

void Facility::remove_coach(std::string_view lastName) {
    auto it = coaches.find(lastName);
    if (it == coaches.end()) {
        throw ObjectNotFoundException("Coach", std::string(lastName), std::format("facility '{}'", name));
    }
    coaches.erase(it);
    std::cout << std::format("-> SUCCESS: Coach {} removed from {}.\n", lastName, name);
}

void Facility::remove_coach_at(std::size_t number) {
    if (number == 0 || number > coaches.size()) {
        throw IndexOutOfRangeException("Coach", number, coaches.size());
    }
    coaches.erase(std::next(coaches.begin(), static_cast<std::ptrdiff_t>(number - 1)));
    std::cout << std::format("-> SUCCESS: Coach #{} removed from {}.\n", number, name);
}

void Facility::clear_coaches() {
    if (coaches.empty()) {
        throw InvalidOperationException(std::format("facility '{}' has no coaches to remove.", name));
    }
    coaches.clear();
    std::cout << std::format("-> SUCCESS: All coaches removed from {}.\n", name);
}

const Coach& Facility::get_coach_at(std::size_t number) const {
    if (number == 0 || number > coaches.size()) {
        throw IndexOutOfRangeException("Coach", number, coaches.size());
    }
    return std::next(coaches.begin(), static_cast<std::ptrdiff_t>(number - 1))->second;
}

Collection<Coach> Facility::get_coaches_collection() const {
    Collection<Coach> result;
    for (const auto& [coachKey, coach] : coaches) {
        result.add(coach);
    }
    return result;
}

void Facility::show_coaches() const {
    if (coaches.empty()) {
        std::cout << "No coaches assigned to this facility.\n";
        return;
    }
    std::size_t number = 1;
    for (const auto& [coachKey, coach] : coaches) {
        std::cout << number++ << ". ";
        coach.print_info();
    }
}

void Facility::print_full_info(std::ostream& os) const {
    os << std::format("Facility: {}\nType: {}\nCapacity: {} people\nMax Daily Capacity: {} people\nSports: ",
        name, get_type_name(), capacity, calculate_max_daily_capacity());
    if (sports.empty()) {
        os << "None";
    }
    else {
        std::size_t shown = 0;
        for (const auto& sport : sports) {
            os << sport << (++shown < sports.size() ? ", " : "");
        }
    }
    os << std::format("\nCoaches ({}):\n", coaches.size());
    if (coaches.empty()) {
        os << "  None\n";
    }
    else {
        for (const auto& [coachKey, coach] : coaches) {
            os << std::format("  - {} ({}, Group: {}/{})\n",
                coach.get_last_name(), coach.get_sport(), coach.get_current_group_size(), coach.get_max_group_size());
        }
    }
}

bool Facility::operator==(const Facility& other) const {
    return name == other.name;
}