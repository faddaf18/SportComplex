#pragma once
#include <cstddef>
#include <string>
#include "SportComplex.h"

class StateStorage {
public:
    static constexpr int FORMAT_VERSION = 1;

    static void save(const SportComplex& complex, const std::string& path);
    static SportComplex load(const std::string& path, std::size_t& line);
};
