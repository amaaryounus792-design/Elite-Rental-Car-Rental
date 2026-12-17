#include "FileHandler.h"
#include <fstream>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

void FileHandler::ensureFile(const std::string& path, const nlohmann::json& defaultValue) {
    if (!fs::exists(path)) {
        fs::create_directories(fs::path(path).parent_path());
        std::ofstream out(path);
        out << defaultValue.dump(2);
        out.close();
    } else {
        // Validate JSON; if corrupt, back up and reset.
        std::ifstream in(path);
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        if (content.find_first_not_of(" \t\r\n") == std::string::npos) {
            std::ofstream out(path);
            out << defaultValue.dump(2);
            out.close();
            return;
        }
        try {
            auto parsed = nlohmann::json::parse(content);
            (void)parsed;
        } catch (...) {
            std::string backup = path + ".corrupt";
            std::ofstream bk(backup);
            bk << content;
            bk.close();
            std::ofstream out(path);
            out << defaultValue.dump(2);
            out.close();
        }
    }
}

nlohmann::json FileHandler::readJson(const std::string& path, const nlohmann::json& defaultValue) {
    ensureFile(path, defaultValue);
    std::ifstream in(path);
    if (!in.is_open()) return defaultValue;
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    if (content.find_first_not_of(" \t\r\n") == std::string::npos) return defaultValue;
    try {
        return nlohmann::json::parse(content);
    } catch (...) {
        return defaultValue;
    }
}

bool FileHandler::writeJson(const std::string& path, const nlohmann::json& data) {
    fs::create_directories(fs::path(path).parent_path());
    std::string tempPath = path + ".tmp";
    {
        std::ofstream out(tempPath, std::ios::trunc);
        if (!out.is_open()) return false;
        out << data.dump(2);
        out.flush();
        out.close();
    }
    std::error_code ec;
    fs::rename(tempPath, path, ec);
    if (ec) {
        fs::remove(path, ec);
        fs::rename(tempPath, path, ec);
    }
    return !ec;
}

std::vector<nlohmann::json> FileHandler::readArray(const std::string& path) {
    nlohmann::json doc = readJson(path, nlohmann::json::array());
    std::vector<nlohmann::json> out;
    if (doc.is_array()) {
        for (const auto& e : doc) out.push_back(e);
    }
    return out;
}

bool FileHandler::writeArray(const std::string& path, const std::vector<nlohmann::json>& items) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& e : items) arr.push_back(e);
    return writeJson(path, arr);
}

void FileHandler::initializeDataDirectory(const std::string& dataDir) {
    ensureFile(dataDir + "/cars.json", nlohmann::json::array());
    ensureFile(dataDir + "/customers.json", nlohmann::json::array());
    ensureFile(dataDir + "/bookings.json", nlohmann::json::array());
    ensureFile(dataDir + "/contact_messages.json", nlohmann::json::array());
    ensureFile(dataDir + "/admin.json", nlohmann::json::object());
}