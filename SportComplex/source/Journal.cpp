#include "Journal.h"
#include "exceptions/FileOpenException.h"
#include "exceptions/FileReadException.h"
#include "exceptions/FileWriteException.h"
#include <chrono>
#include <format>
#include <fstream>

Journal::Journal(std::string filePath) : path(std::move(filePath)) {}

void Journal::append(const std::string_view& message) {

    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const auto local_time = std::chrono::current_zone()->to_local(now);
    const std::string line = std::format("[{:%Y-%m-%d %H:%M:%S}] {}", local_time, message);

    std::ofstream out(path, std::ios::app);
    if (!out.is_open()) {
        throw FileOpenException(path, "appending to the journal");
    }
    out << line << '\n';
    out.flush();
    if (!out) {
        throw FileWriteException(path, "the journal record was not written");
    }

    recent.push_back(line);
    if (recent.size() > RECENT_LIMIT) {
        recent.pop_front();
    }
}

std::vector<std::string> Journal::read_all() const {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw FileOpenException(path, "reading the journal");
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }
    if (in.bad()) {
        throw FileReadException(path, "input/output error");
    }
    return lines;
}
