#pragma once
#include <format>
#include <string>
#include "exceptions/SportComplexException.h"

class FileOpenException : public SportComplexException {
private:
    std::string path;

public:
    FileOpenException(const std::string& filePath, const std::string& purpose)
        : SportComplexException(std::format("Cannot open file '{}' for {}.", filePath, purpose)), path(filePath) {}

    const std::string& get_path() const { return path; }
};
