#pragma once
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include "Coach.h"
#include "Collection.h"

class Facility {
private:
    static constexpr int SPORTS_COUNT = 3;
    std::string name = "Unknown";
    int capacity = 0;
    std::set<std::string, std::less<>> sports;
    std::map<std::string, Coach, std::less<>> coaches;

public:
    Facility() = default;
    Facility(std::string_view n, int cap);
    virtual ~Facility() = default;

    void add_sport(std::string_view sportName);
    bool has_sport(std::string_view sportName) const;
    void remove_sport(std::size_t number);
    void clear_sports();
    const std::string& get_sport_at(std::size_t number) const;
    const std::set<std::string, std::less<>>& get_sports() const { return sports; }
    void clear_and_reset_sports();
    void set_capacity(int newCap);
    void set_name(std::string_view newName);
    void print_short_info() const;

    void add_coach(std::string_view lastName, std::string_view sport, int maxGroup);
    void add_coach(Coach coach);
    void enroll_to_coach(std::string_view coachLastName, int people);
    void remove_coach(std::string_view lastName);
    void remove_coach_at(std::size_t number);
    void clear_coaches();
    const Coach& get_coach_at(std::size_t number) const;
    const std::map<std::string, Coach, std::less<>>& get_coaches() const { return coaches; }
    Collection<Coach> get_coaches_collection() const;
    void show_coaches() const;

    std::string get_name() const { return name; }
    int get_capacity() const { return capacity; }

    virtual std::string_view get_type_name() const = 0;
    virtual int calculate_max_daily_capacity() const = 0;
    virtual void print_full_info(std::ostream& os) const;

    bool operator==(const Facility& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Facility& f) {
        f.print_full_info(os);
        return os;
    }
};