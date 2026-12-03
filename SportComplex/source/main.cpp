#include <iostream>
#include <memory>
#include <string>
#include "SportComplex.h"
#include "Gym.h"
#include "SwimmingPool.h"
#include "Stadium.h"
#include "Collection.h"
#include "Input.h"
#include <filesystem>
#include <format>
#include <system_error>
#include "exceptions/SportComplexException.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/DuplicateIdException.h"
#include "exceptions/ConstraintViolationException.h"
#include "exceptions/BrokenRelationException.h"
#include "exceptions/InvalidOperationException.h"
#include "exceptions/FileOpenException.h"
#include "exceptions/FileReadException.h"
#include "exceptions/FileWriteException.h"
#include "exceptions/InvalidFileFormatException.h"

namespace app_detail {

    bool try_restore_state(SportComplex& complex) {
        std::error_code existsError;
        if (!std::filesystem::exists(std::string(SportComplex::DEFAULT_STATE_FILE), existsError)) {
            return false;
        }
        std::size_t errorLine = 0;
        try {
            complex.load_state(std::string(SportComplex::DEFAULT_STATE_FILE), errorLine);
            std::cout << std::format("State restored from '{}'.\n", SportComplex::DEFAULT_STATE_FILE);
            return true;
        }
        catch (const FileOpenException& e) {
            std::cout << std::format("[FILE NOT OPENED] {}\nStarting with the initial data.\n", e.what());
        }
        catch (const FileReadException& e) {
            std::cout << std::format("[READ ERROR] {}\nStarting with the initial data.\n", e.what());
        }
        catch (const InvalidFileFormatException& e) {
            std::cout << std::format("[BAD FILE FORMAT] {}\nStarting with the initial data.\n", e.what());
        }
        catch (const SportComplexException& e) {
            std::cout << std::format("[SAVED STATE REJECTED] {} (stopped at line {})\nStarting with the initial data.\n", e.what(), errorLine);
        }
        return false;
    }

    void seed_initial_data(SportComplex& complex) {
        try {
            auto gym = std::make_unique<Gym>("Power Gym", 30, 15);
            gym->add_sport("Fitness");
            gym->add_sport("Powerlifting");
            gym->add_coach("Smith", "Fitness", 15);
            complex += std::move(gym);

            auto pool = std::make_unique<SwimmingPool>("Blue Wave", 50, 6);
            pool->add_sport("Swimming");
            pool->add_sport("Water Polo");
            pool->add_coach("Johnson", "Swimming", 12);
            complex += std::move(pool);

            auto stadium = std::make_unique<Stadium>("Central Arena", 200, true);
            stadium->add_sport("Football");
            stadium->add_sport("Athletics");
            stadium->add_coach("Williams", "Football", 20);
            complex += std::move(stadium);
        }
        catch (const InvalidDataException& e) {
            std::cout << std::format("[INVALID DATA] Initial data could not be loaded completely: {}\n", e.what());
        }
        catch (const DuplicateIdException& e) {
            std::cout << std::format("[DUPLICATE] Initial data could not be loaded completely: {}\n", e.what());
        }
        catch (const ConstraintViolationException& e) {
            std::cout << std::format("[LIMIT VIOLATED] Initial data could not be loaded completely: {}\n", e.what());
        }
        catch (const BrokenRelationException& e) {
            std::cout << std::format("[BROKEN LINK] Initial data could not be loaded completely: {}\n", e.what());
        }
    }

    void print_menu() {
        std::cout << "\n=== COMPLEX MENU ===\n";
        std::cout << "1. Short info\n";
        std::cout << "2. Full info\n";
        std::cout << "3. Add new coach to facility\n";
        std::cout << "4. Enroll athletes to coach\n";
        std::cout << "5. Edit facility\n";
        std::cout << "6. Add new facility\n";
        std::cout << "7. Remove last facility\n";
        std::cout << "8. Show specific features\n";
        std::cout << "9. Show facility by number\n";
        std::cout << "10. Remove facility by number\n";
        std::cout << "11. Search facilities\n";
        std::cout << "12. Statistics (counts, totals)\n";
        std::cout << "13. Clear all facilities\n";
        std::cout << "14. Show coach by number\n";
        std::cout << "15. Remove coach / clear coaches\n";
        std::cout << "16. Search coaches\n";
        std::cout << "17. Manage facility sports\n";
        std::cout << "18. Save state to file\n";
        std::cout << "19. Load state from file\n";
        std::cout << "20. Show journal\n";
        std::cout << "21. Add note to journal\n";
        std::cout << "22. Create text report\n";
        std::cout << "23. Sort facilities\n";
        std::cout << "24. Minimum / maximum\n";
        std::cout << "25. Group / classify\n";
        std::cout << "26. Search by several criteria\n";
        std::cout << "27. Detailed statistics\n";
        std::cout << "28. Recent events\n";
        std::cout << "0. Exit\n";
    }

    void execute_menu_choice(SportComplex& complex, int choice) {
        switch (choice) {
        case 1:
            complex.show_all_short();
            break;
        case 2:
            complex.show_all_full();
            break;
        case 3:
            complex.add_coach_menu();
            break;
        case 4:
            complex.enroll_to_coach_menu();
            break;
        case 5:
            complex.edit_facility_menu();
            break;
        case 6:
            complex.create_and_add_facility();
            break;
        case 7:
            --complex;
            std::cout << "Last facility removed.\n";
            break;
        case 8:
            complex.show_specific_features(std::cout);
            break;
        case 9:
            complex.show_facility_by_index_menu();
            break;
        case 10:
            complex.remove_facility_by_index_menu();
            break;
        case 11:
            complex.search_facilities_menu();
            break;
        case 12:
            complex.show_statistics();
            break;
        case 13:
            complex.clear_facilities_menu();
            break;
        case 14:
            complex.show_coach_by_index_menu();
            break;
        case 15:
            complex.remove_coach_menu();
            break;
        case 16:
            complex.search_coaches_menu();
            break;
        case 17:
            complex.manage_sports_menu();
            break;
        case 18:
            complex.save_state_menu();
            break;
        case 19:
            complex.load_state_menu();
            break;
        case 20:
            complex.show_journal_menu();
            break;
        case 21:
            complex.add_journal_note_menu();
            break;
        case 22:
            complex.write_report_menu();
            break;
        case 23:
            complex.sort_facilities_menu();
            break;
        case 24:
            complex.min_max_menu();
            break;
        case 25:
            complex.group_menu();
            break;
        case 26:
            complex.advanced_search_menu();
            break;
        case 27:
            complex.detailed_statistics_menu();
            break;
        case 28:
            complex.recent_events_menu();
            break;
        case 0:
            std::cout << "Program terminated.\n";
            break;
        default:
            std::cout << "Invalid menu option.\n";
        }
    }

    void save_state_on_exit(SportComplex& complex) {
        try {
            complex.save_state(std::string(SportComplex::DEFAULT_STATE_FILE));
            std::cout << std::format("State saved to '{}'.\n", SportComplex::DEFAULT_STATE_FILE);
            complex.log_event("Program finished, state saved");
        }
        catch (const FileOpenException& e) {
            std::cout << std::format("[FILE NOT OPENED] {}\nThe state was not saved on exit.\n", e.what());
        }
        catch (const FileWriteException& e) {
            std::cout << std::format("[WRITE ERROR] {}\nThe state was not saved on exit.\n", e.what());
        }
    }
}

int main() {
    SportComplex complex("Student Complex");

    const bool restored = app_detail::try_restore_state(complex);
    if (!restored) {
        app_detail::seed_initial_data(complex);
    }
    complex.log_event(restored ? "Program started, state restored from the file" : "Program started with the initial data");

    int choice = -1;
    while (choice != 0) {
        app_detail::print_menu();

        try {
            choice = input::read_int("Your choice: ", "menu choice");
            if (std::cin.eof()) {
                choice = 0;
                break;
            }
        }
        catch (const InvalidDataException& e) {
            std::cout << std::format("[INVALID DATA] {}\nCheck the value of '{}' and try again.\n", e.what(), e.get_field());
            choice = std::cin.eof() ? 0 : -1;
            continue;
        }

        try {
            app_detail::execute_menu_choice(complex, choice);
        }
        catch (const InvalidOperationException& e) {
            std::cout << std::format("[NOT ALLOWED] {}\n", e.what());
        }
        catch (const SportComplexException& e) {
            std::cout << std::format("[ERROR] Unexpected program error: {}\n", e.what());
        }
    }

    app_detail::save_state_on_exit(complex);
    return 0;
}