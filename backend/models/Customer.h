#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct Customer {
    std::string id;
    std::string fullName;
    std::string email;
    std::string phone;
    std::string passwordHash;
    std::string salt;
    bool active = true;
    std::string createdAt;

    nlohmann::json toJson(bool includeSecrets = false) const {
        nlohmann::json j = {
            {"id", id}, {"fullName", fullName}, {"email", email},
            {"phone", phone}, {"active", active}, {"createdAt", createdAt}
        };
        if (includeSecrets) {
            j["passwordHash"] = passwordHash;
            j["salt"] = salt;
        }
        return j;
    }

    static Customer fromJson(const nlohmann::json& j) {
        Customer c;
        c.id = j.value("id", "");
        c.fullName = j.value("fullName", "");
        c.email = j.value("email", "");
        c.phone = j.value("phone", "");
        c.passwordHash = j.value("passwordHash", "");
        c.salt = j.value("salt", "");
        c.active = j.value("active", true);
        c.createdAt = j.value("createdAt", "");
        return c;
    }
};