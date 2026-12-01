#pragma once
#include <cstddef>
#include <format>
#include <string>
#include "exceptions/SportComplexException.h"

class InvalidFileFormatException : public SportComplexException {
private:
    std::string path;
    std::size_t line;

public:
    InvalidFileFormatException(const std::string& filePath, std::size_t lineNumber, const std::string& reason)
        : SportComplexException(std::format("File '{}' is damaged or has a wrong format (line {}): {}", filePath, lineNumber, reason)),
        path(filePath), line(lineNumber) {}

    const std::string& get_path() const { return path; }
    std::size_t get_line() const { return line; }
};
