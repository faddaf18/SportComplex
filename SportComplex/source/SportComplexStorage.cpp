#include "SportComplex.h"
#include "Input.h"
#include "ReportWriter.h"
#include "StateStorage.h"
#include "exceptions/BrokenRelationException.h"
#include "exceptions/ConstraintViolationException.h"
#include "exceptions/DuplicateIdException.h"
#include "exceptions/FileOpenException.h"
#include "exceptions/FileReadException.h"
#include "exceptions/FileWriteException.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/InvalidFileFormatException.h"
#include "exceptions/ObjectNotFoundException.h"
#include <algorithm>
#include <filesystem>
#include <format>
#include <iostream>

using input::read_line;

static std::string ask_file_name(std::string_view defaultName) {
    std::string name = read_line(std::format("Enter file name (empty = {}): ", defaultName), "file name");
    if (name.empty()) {
        return std::string(defaultName);
    }
    if (!std::filesystem::path(name).has_extension()) {
        name += ".txt";
    }
    return name;
}

Facility* SportComplex::find_facility(std::string_view name) {
    const auto* hall = halls.find_if([name](const std::unique_ptr<Facility>& f) { return f->get_name() == name; });
    return hall != nullptr ? hall->get() : nullptr;
}

void SportComplex::log_event(const std::string& event) const {
    try {
        journal.append(event);
        save_state(std::string(DEFAULT_STATE_FILE));
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[JOURNAL] The event was not recorded, the program continues: {}\n", e.what());
    }
    catch (const FileWriteException& e) {
        std::cout << std::format("[JOURNAL] The last record may be incomplete, the program continues: {}\n", e.what());
    }
}

void SportComplex::save_state(const std::string& path) const {
    StateStorage::save(*this, path);
}

void SportComplex::load_state(const std::string& path, std::size_t& line) {
    SportComplex loaded = StateStorage::load(path, line);
    complexName = std::move(loaded.complexName);
    halls = std::move(loaded.halls);
}

void SportComplex::save_state_menu() const {
    try {
        const std::string path = ask_file_name(DEFAULT_STATE_FILE);
        save_state(path);
        std::cout << std::format("State saved to '{}': {} facilities.\n", path, halls.get_size());
        log_event(std::format("State saved to '{}'", path));
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nThe state was not saved.\n", e.what());
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[FILE NOT OPENED] {}\nCheck the folder name and the write permissions. The state was not saved.\n", e.what());
    }
    catch (const FileWriteException& e) {
        std::cout << std::format("[WRITE ERROR] {}\nThe previous state file (if any) was left untouched.\n", e.what());
    }
}

void SportComplex::load_state_menu() {
    std::size_t line = 0;
    try {
        const std::string path = ask_file_name(DEFAULT_STATE_FILE);
        load_state(path, line);
        std::cout << std::format("State loaded from '{}': {} facilities.\n", path, halls.get_size());
        log_event(std::format("State loaded from '{}'", path));
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nThe values in the file were rejected (stopped at line {}). Current data was not changed.\n", e.what(), line);
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[FILE NOT OPENED] {}\nCheck that the file exists (save the state first). Current data was not changed.\n", e.what());
    }
    catch (const FileReadException& e) {
        std::cout << std::format("[READ ERROR] {}\nCurrent data was not changed.\n", e.what());
    }
    catch (const InvalidFileFormatException& e) {
        std::cout << std::format("[BAD FILE FORMAT] {}\nOpen the file and check line {}. Current data was not changed.\n", e.what(), e.get_line());
    }
    catch (const DuplicateIdException& e) {
        std::cout << std::format("[DUPLICATE IN FILE] {}\nIdentifiers in the file must be unique (stopped at line {}). Current data was not changed.\n", e.what(), line);
    }
    catch (const ObjectNotFoundException& e) {
        std::cout << std::format("[MISSING LINKED OBJECT] {}\nThe record refers to an object that is not described earlier in the file (line {}). Current data was not changed.\n", e.what(), line);
    }
    catch (const ConstraintViolationException& e) {
        std::cout << std::format("[FILE BREAKS A LIMIT] {}\nThe data violate the rule '{}' (line {}). Current data was not changed.\n", e.what(), e.get_constraint(), line);
    }
    catch (const BrokenRelationException& e) {
        std::cout << std::format("[FILE BREAKS A LINK] {}\nThe records are inconsistent with each other (line {}). Current data was not changed.\n", e.what(), line);
    }
}

void SportComplex::show_journal_menu() const {
    try {
        const std::vector<std::string> lines = journal.read_all();
        if (lines.empty()) {
            std::cout << "The journal is empty.\n";
            return;
        }
        std::cout << std::format("\n=== Journal '{}' ({} records) ===\n", journal.get_path(), lines.size());
        std::ranges::for_each(lines, [](const std::string& record) { std::cout << record << "\n"; });
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[FILE NOT OPENED] {}\nThe journal is created by the first recorded event.\n", e.what());
    }
    catch (const FileReadException& e) {
        std::cout << std::format("[READ ERROR] {}\nThe journal could not be shown completely.\n", e.what());
    }
}

void SportComplex::add_journal_note_menu() {
    try {
        const std::string note = read_line("Enter a note for the journal: ", "journal note");
        if (note.empty()) {
            throw InvalidDataException("journal note", "must not be empty");
        }
        journal.append("NOTE: " + note);
        std::cout << "The note was added to the journal.\n";
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nNothing was written to the journal.\n", e.what());
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[FILE NOT OPENED] {}\nThe note was not saved.\n", e.what());
    }
    catch (const FileWriteException& e) {
        std::cout << std::format("[WRITE ERROR] {}\nThe note may be incomplete.\n", e.what());
    }
}

void SportComplex::write_report_menu() const {
    try {
        const std::string path = ask_file_name(DEFAULT_REPORT_FILE);
        ReportWriter::write(*this, path);
        std::cout << std::format("The report was written to '{}'.\n", path);
        log_event(std::format("Report written to '{}'", path));
    }
    catch (const InvalidDataException& e) {
        std::cout << std::format("[INVALID DATA] {}\nThe report was not created.\n", e.what());
    }
    catch (const FileOpenException& e) {
        std::cout << std::format("[FILE NOT OPENED] {}\nThe report was not created.\n", e.what());
    }
    catch (const FileWriteException& e) {
        std::cout << std::format("[WRITE ERROR] {}\nThe report file may be incomplete.\n", e.what());
    }
}
