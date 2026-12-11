#include "core/TextUtils.h"

namespace TextUtils
{
    std::string trim(const std::string& text)
    {
        const std::string spaces = " \t\r\n";
        std::size_t start = text.find_first_not_of(spaces);
        if (start == std::string::npos) {
            return "";
        }
        std::size_t end = text.find_last_not_of(spaces);
        return text.substr(start, end - start + 1);
    }

    bool isBlank(const std::string& text)
    {
        return trim(text).empty();
    }

    int splitLine(const std::string& line, char separator, std::string fields[], int maxFields)
    {
        int count = 0;
        std::string piece;
        for (char ch : line) {
            if (ch == separator) {
                if (count < maxFields) {
                    fields[count] = trim(piece);
                }
                count++;
                piece.clear();
            }
            else {
                piece += ch;
            }
        }
        if (count < maxFields) {
            fields[count] = trim(piece);
        }
        count++;
        return count;
    }
}