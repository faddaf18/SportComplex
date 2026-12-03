#include "StateStorage.h"
#include "Gym.h"
#include "Stadium.h"
#include "SwimmingPool.h"
#include "exceptions/ConstraintViolationException.h"
#include "exceptions/DuplicateIdException.h"
#include "exceptions/FileOpenException.h"
#include "exceptions/FileReadException.h"
#include "exceptions/FileWriteException.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/InvalidFileFormatException.h"
#include "exceptions/ObjectNotFoundException.h"
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <system_error>
#include <vector>

namespace storage_detail {

    std::string escape(std::string_view text) {
        std::string result;
        for (char c : text) {
            switch (c) {
            case '\\': result += R"(\\)"; break;
            case ';':  result += R"(\;)"; break;
            case '\n': result += R"(\n)"; break;
            case '\r': result += R"(\r)"; break;
            default:   result += c;
            }
        }
        return result;
    }

    void append_escaped_char(std::string& field, const std::string& text, std::size_t& index, const std::string& path, std::size_t line) {
        if (++index >= text.size()) {
            throw InvalidFileFormatException(path, line, "line ends with an incomplete escape sequence");
        }
        switch (text[index]) {
        case '\\': field += '\\'; break;
        case ';':  field += ';'; break;
        case 'n':  field += '\n'; break;
        case 'r':  field += '\r'; break;
        default:
            throw InvalidFileFormatException(path, line, std::format("unknown escape sequence '\\{}'", text[index]));
        }
    }

    std::vector<std::string> split_fields(const std::string& text, const std::string& path, std::size_t line) {
        std::vector<std::string> fields(1);
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (c == ';') {
                fields.emplace_back();
            }
            else if (c == '\\') {
                append_escaped_char(fields.back(), text, i, path, line);
            }
            else {
                fields.back() += c;
            }
        }
        return fields;
    }

    int parse_int(const std::string& text, const std::string& what, const std::string& path, std::size_t line) {
        int value = 0;
        const char* first = text.data();
        const char* last = text.data() + text.size();
        auto [ptr, ec] = std::from_chars(first, last, value);
        if (text.empty() || ec != std::errc{} || ptr != last) {
            throw InvalidFileFormatException(path, line, std::format("field '{}' must be an integer, got '{}'", what, text));
        }
        return value;
    }

    void expect_fields(const std::vector<std::string>& fields, std::size_t count, const std::string& path, std::size_t line) {
        if (fields.size() != count) {
            throw InvalidFileFormatException(path, line,
                std::format("record {} must have {} fields, found {}", fields[0], count, fields.size()));
        }
    }

    std::string where(const std::string& path, std::size_t line) {
        return std::format("file '{}' (line {})", path, line);
    }

    std::unique_ptr<Facility> make_facility(const std::vector<std::string>& f, const std::string& path, std::size_t line) {
        const std::string& type = f[1];
        const int capacity = parse_int(f[3], "capacity", path, line);
        const int extra = parse_int(f[4], "extra", path, line);
        if (type == "GYM") {
            if (extra < 0) throw InvalidDataException("equipment count", std::format("must not be negative (got {})", extra));
            return std::make_unique<Gym>(f[2], capacity, extra);
        }
        if (type == "POOL") {
            if (extra < 0) throw InvalidDataException("lane count", std::format("must not be negative (got {})", extra));
            return std::make_unique<SwimmingPool>(f[2], capacity, extra);
        }
        if (type == "STADIUM") {
            if (extra != 0 && extra != 1) throw InvalidDataException("lighting", std::format("must be 0 or 1 (got {})", extra));
            return std::make_unique<Stadium>(f[2], capacity, extra == 1);
        }
        throw InvalidFileFormatException(path, line, std::format("unknown facility type '{}'", type));
    }

    Facility& linked_facility(SportComplex& complex, const std::string& name, const std::string& path, std::size_t line) {
        Facility* facility = complex.find_facility(name);
        if (facility == nullptr) {
            throw ObjectNotFoundException("Facility", name, where(path, line));
        }
        return *facility;
    }

    std::string facility_token(const Facility& facility) {
        if (dynamic_cast<const Gym*>(&facility) != nullptr) return "GYM";
        if (dynamic_cast<const SwimmingPool*>(&facility) != nullptr) return "POOL";
        return "STADIUM";
    }

    int facility_extra(const Facility& facility) {
        if (const auto* gym = dynamic_cast<const Gym*>(&facility)) return gym->get_equipment_count();
        if (const auto* pool = dynamic_cast<const SwimmingPool*>(&facility)) return pool->get_lane_count();
        if (const auto* stadium = dynamic_cast<const Stadium*>(&facility)) return stadium->get_lighting() ? 1 : 0;
        return 0;
    }

    void write_records(std::ofstream& out, const SportComplex& complex, std::size_t& facilities, std::size_t& coaches) {
        out << std::format("SPORTCOMPLEX-STATE;{}\n", StateStorage::FORMAT_VERSION);
        out << std::format("COMPLEX;{}\n", escape(complex.get_name()));
        for (const auto& hall : complex.get_halls()) {
            out << std::format("FACILITY;{};{};{};{}\n", facility_token(*hall), escape(hall->get_name()),
                hall->get_capacity(), facility_extra(*hall));
            ++facilities;
        }
        for (const auto& hall : complex.get_halls()) {
            for (const auto& sport : hall->get_sports()) {
                out << std::format("SPORT;{};{}\n", escape(hall->get_name()), escape(sport));
            }
        }
        for (const auto& hall : complex.get_halls()) {
            for (const auto& [coachKey, coach] : hall->get_coaches()) {
                out << std::format("COACH;{};{};{};{};{}\n", escape(hall->get_name()), escape(coach.get_last_name()),
                    escape(coach.get_sport()), coach.get_max_group_size(), coach.get_current_group_size());
                ++coaches;
            }
        }
        out << std::format("END;{};{}\n", facilities, coaches);
        out.flush();
    }

    bool read_next_line(std::ifstream& in, std::string& text, std::size_t& line, const std::string& path) {
        if (!std::getline(in, text)) {
            if (in.bad()) {
                throw FileReadException(path, std::format("input/output error after line {}", line));
            }
            return false;
        }
        ++line;
        if (!text.empty() && text.back() == '\r') text.pop_back();
        return true;
    }

    std::string parse_header_and_complex(std::ifstream& in, std::string& text, std::size_t& line, const std::string& path) {
        if (!read_next_line(in, text, line, path)) {
            throw InvalidFileFormatException(path, 1, "the file is empty");
        }
        auto header = split_fields(text, path, line);
        if (header.size() != 2 || header[0] != "SPORTCOMPLEX-STATE") {
            throw InvalidFileFormatException(path, line, "this is not a SportComplex state file");
        }
        if (parse_int(header[1], "format version", path, line) != StateStorage::FORMAT_VERSION) {
            throw InvalidFileFormatException(path, line, std::format("unsupported format version {}", header[1]));
        }

        if (!read_next_line(in, text, line, path)) {
            throw InvalidFileFormatException(path, line + 1, "the COMPLEX record is missing");
        }
        auto complexRecord = split_fields(text, path, line);
        if (complexRecord[0] != "COMPLEX") {
            throw InvalidFileFormatException(path, line, "the COMPLEX record must follow the header");
        }
        expect_fields(complexRecord, 2, path, line);
        if (complexRecord[1].empty()) {
            throw InvalidDataException("complex name", "must not be empty");
        }
        return complexRecord[1];
    }

    void process_coach_record(SportComplex& result, const std::vector<std::string>& f, const std::string& path, std::size_t line, std::size_t& coaches) {
        expect_fields(f, 6, path, line);
        Facility& owner = linked_facility(result, f[1], path, line);
        const int maxGroup = parse_int(f[4], "max group size", path, line);
        const int current = parse_int(f[5], "current group size", path, line);
        if (current < 0) {
            throw InvalidDataException("current group size", std::format("must not be negative (got {})", current));
        }
        Coach coach(f[2], f[3], maxGroup);
        if (current > 0) {
            coach.enroll(current);
        }
        owner.add_coach(std::move(coach));
        ++coaches;
    }

    void process_body_record(SportComplex& result, const std::vector<std::string>& f, const std::string& path,
        std::size_t line, std::size_t& facilities, std::size_t& coaches, bool& ended) {
        const std::string& kind = f[0];
        if (kind == "FACILITY") {
            expect_fields(f, 5, path, line);
            if (result.find_facility(f[2]) != nullptr) {
                throw DuplicateIdException("Facility", f[2], where(path, line));
            }
            result += make_facility(f, path, line);
            ++facilities;
        }
        else if (kind == "SPORT") {
            expect_fields(f, 3, path, line);
            linked_facility(result, f[1], path, line).add_sport(f[2]);
        }
        else if (kind == "COACH") {
            process_coach_record(result, f, path, line, coaches);
        }
        else if (kind == "END") {
            expect_fields(f, 3, path, line);
            if (parse_int(f[1], "facility count", path, line) != static_cast<int>(facilities) ||
                parse_int(f[2], "coach count", path, line) != static_cast<int>(coaches)) {
                throw InvalidFileFormatException(path, line, "record counts do not match (the file was cut or edited)");
            }
            ended = true;
        }
        else {
            throw InvalidFileFormatException(path, line, std::format("unknown record type '{}'", kind));
        }
    }
}

void StateStorage::save(const SportComplex& complex, const std::string& path) {
    const std::filesystem::path tempPath(path + ".tmp");
    std::size_t facilities = 0;
    std::size_t coaches = 0;
    {
        std::ofstream out(tempPath, std::ios::trunc);
        if (!out.is_open()) {
            throw FileOpenException(path, "saving the state");
        }
        storage_detail::write_records(out, complex, facilities, coaches);
        if (!out) {
            out.close();
            std::error_code ignored;
            std::filesystem::remove(tempPath, ignored);
            throw FileWriteException(path, "the data was not fully written (disk full or write error)");
        }
    }

    std::error_code ec;
    std::filesystem::rename(tempPath, path, ec);
    if (ec) {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        throw FileWriteException(path, std::format("cannot replace the old file: {}", ec.message()));
    }
}

SportComplex StateStorage::load(const std::string& path, std::size_t& line) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw FileOpenException(path, "loading the state");
    }

    line = 0;
    std::string text;
    const std::string complexName = storage_detail::parse_header_and_complex(in, text, line, path);

    SportComplex result(complexName);
    std::size_t facilities = 0;
    std::size_t coaches = 0;
    bool ended = false;

    while (!ended && storage_detail::read_next_line(in, text, line, path)) {
        if (text.empty()) continue;
        auto f = storage_detail::split_fields(text, path, line);
        storage_detail::process_body_record(result, f, path, line, facilities, coaches, ended);
    }
    if (!ended) {
        throw InvalidFileFormatException(path, line, "unexpected end of file: the END record is missing");
    }
    return result;
}