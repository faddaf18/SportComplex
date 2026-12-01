#pragma once
#include <string>
#include "SportComplex.h"

class ReportWriter {
public:
    static void write(const SportComplex& complex, const std::string& path);
};
