#pragma once
#include <string>

namespace TextUtils
{
    std::string trim(const std::string& text);
    bool isBlank(const std::string& text);
    int splitLine(const std::string& line, char separator, std::string fields[], int maxFields);
}