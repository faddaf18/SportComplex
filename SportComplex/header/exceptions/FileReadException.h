#pragma once
#include <format>
#include <string>
#include "exceptions/SportComplexException.h"

class FileReadException : public SportComplexException {
private:
    std::string path;

public:
    FileReadException(const std::string& filePath, const std::string& reason)
        : SportComplexException(std::format("Error while reading file '{}': {}", filePath, reason)), path(filePath) {}

    const std::string& get_path() const { return path; }
};
