#pragma once
#include <string>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>

namespace helpers {

inline std::string generateId(const std::string& prefix) {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);
    std::ostringstream oss;
    oss << prefix << "-" << ms % 1000000 << "-" << dis(gen);
    return oss.str();
}

inline std::string generateToken() {
    static const char* chars = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 61);
    std::string token;
    for (int i = 0; i < 48; ++i) token += chars[dis(gen)];
    return token;
}

inline std::string generateSalt() {
    static const char* chars = "0123456789abcdef";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    std::string s;
    for (int i = 0; i < 32; ++i) s += chars[dis(gen)];
    return s;
}

// Returns number of days between two YYYY-MM-DD dates (b - a)
inline long daysBetween(const std::string& a, const std::string& b) {
    auto parse = [](const std::string& d) -> std::tm {
        std::tm t{};
        t.tm_year = std::stoi(d.substr(0,4)) - 1900;
        t.tm_mon  = std::stoi(d.substr(5,2)) - 1;
        t.tm_mday = std::stoi(d.substr(8,2));
        return t;
    };
    std::tm ta = parse(a), tb = parse(b);
    std::time_t ta_t = std::mktime(&ta);
    std::time_t tb_t = std::mktime(&tb);
    return static_cast<long>(std::difftime(tb_t, ta_t) / 86400.0);
}

inline std::string today() {
    std::time_t t = std::time(nullptr);
    std::tm* tm = std::localtime(&t);
    std::ostringstream oss;
    oss << std::setw(4) << (tm->tm_year + 1900) << "-"
        << std::setw(2) << std::setfill('0') << (tm->tm_mon + 1) << "-"
        << std::setw(2) << std::setfill('0') << tm->tm_mday;
    return oss.str();
}

inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

} // namespace helpers