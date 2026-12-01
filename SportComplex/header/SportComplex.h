#pragma once
#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <stdexcept>
#include "Facility.h"
#include "Collection.h"
#include "Journal.h"

class SportComplex {
private:
    static constexpr std::size_t MAX_FACILITIES = 10;
    std::string complexName;
    Collection<std::unique_ptr<Facility>> halls;
    mutable Journal journal{ std::string(DEFAULT_JOURNAL_FILE) };

    Facility& facility_at(std::size_t number);
    const Facility& facility_at(std::size_t number) const;
    void ensure_name_unique(std::string_view name) const;

public:
    static constexpr std::string_view DEFAULT_STATE_FILE = "sportcomplex_state.txt";
    static constexpr std::string_view DEFAULT_REPORT_FILE = "sportcomplex_report.txt";
    static constexpr std::string_view DEFAULT_JOURNAL_FILE = "sportcomplex_journal.log";

    explicit SportComplex(std::string_view name);
    void show_all_short() const;
    void show_all_full() const;
    void create_and_add_facility();
    void edit_facility_menu();
    void add_coach_menu();
    void enroll_to_coach_menu();
    void show_facility_by_index_menu() const;
    void remove_facility_by_index_menu();
    void search_facilities_menu() const;
    void show_statistics() const;
    void clear_facilities_menu();
    void show_coach_by_index_menu() const;
    void manage_sports_menu();
    void remove_coach_menu();
    void search_coaches_menu() const;
    void show_specific_features(std::ostream& os) const;
    void save_state(const std::string& path) const;
    void load_state(const std::string& path, std::size_t& line);
    void save_state_menu() const;
    void load_state_menu();
    void show_journal_menu() const;
    void add_journal_note_menu();
    void write_report_menu() const;
    void log_event(const std::string& event) const;
    void sort_facilities_menu() const;
    void min_max_menu() const;
    void group_menu() const;
    void advanced_search_menu() const;
    void detailed_statistics_menu() const;
    void recent_events_menu() const;

    const std::string& get_name() const { return complexName; }
    const Collection<std::unique_ptr<Facility>>& get_halls() const { return halls; }
    Facility* find_facility(std::string_view name);

    std::size_t get_halls_count() const { return halls.get_size(); }

    SportComplex& operator+=(std::unique_ptr<Facility> f);
    SportComplex& operator--();

};