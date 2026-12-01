#pragma once
#include <format>
#include <string>
#include "exceptions/SportComplexException.h"

class FileWriteException : public SportComplexException {
private:
    std::string path;

public:
    FileWriteException(const std::string& filePath, const std::string& reason)
        : SportComplexException(std::format("Error while writing file '{}': {}", filePath, reason)), path(filePath) {}

    const std::string& get_path() const { return path; }
};
