#pragma once
#include <cstddef>
#include <deque>
#include <string>
#include <vector>

class Journal {
private:
    static constexpr std::size_t RECENT_LIMIT = 10;
    std::string path;
    std::deque<std::string> recent;

public:
    explicit Journal(std::string filePath);

    const std::string& get_path() const { return path; }
    void append(const std::string_view& message);
    std::vector<std::string> read_all() const;
    const std::deque<std::string>& get_recent() const { return recent; }
};
