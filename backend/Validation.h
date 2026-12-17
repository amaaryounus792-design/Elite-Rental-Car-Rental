#pragma once
#include <string>
#include <regex>
#include <algorithm>
#include <cctype>

namespace validation {

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline bool isEmail(const std::string& e) {
    static const std::regex re(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
    return std::regex_match(e, re);
}

inline bool isPhone(const std::string& p) {
    static const std::regex re(R"(^[0-9+\-\s]{7,20}$)");
    return std::regex_match(p, re);
}

inline bool isDate(const std::string& d) {
    // YYYY-MM-DD
    static const std::regex re(R"(^\d{4}-\d{2}-\d{2}$)");
    if (!std::regex_match(d, re)) return false;
    int y = std::stoi(d.substr(0,4));
    int m = std::stoi(d.substr(5,2));
    int day = std::stoi(d.substr(8,2));
    if (y < 2000 || m < 1 || m > 12 || day < 1 || day > 31) return false;
    return true;
}

inline bool isNonEmpty(const std::string& s, size_t minLen = 1) {
    return trim(s).size() >= minLen;
}

inline bool isPositiveNumber(double v) { return v > 0; }

} // namespace validation