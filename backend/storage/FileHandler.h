#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

class FileHandler {
public:
    // Ensures the file exists; if not, creates it with the given default content.
    static void ensureFile(const std::string& path, const nlohmann::json& defaultValue);

    // Reads a JSON document. Returns defaultValue if file missing/empty/corrupt.
    static nlohmann::json readJson(const std::string& path, const nlohmann::json& defaultValue);

    // Writes JSON atomically (temp file + rename).
    static bool writeJson(const std::string& path, const nlohmann::json& data);

    // Convenience: reads array file, returns vector of elements.
    static std::vector<nlohmann::json> readArray(const std::string& path);

    // Convenience: writes vector of elements as array.
    static bool writeArray(const std::string& path, const std::vector<nlohmann::json>& items);

    // Ensures all project data files exist with valid default structures.
    static void initializeDataDirectory(const std::string& dataDir);
};