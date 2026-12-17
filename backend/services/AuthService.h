#pragma once
#include <string>
#include <optional>
#include <nlohmann/json.hpp>
#include "../models/Customer.h"
#include "AppContext.h"

struct AuthResult {
    bool success = false;
    int httpStatus = 400;
    std::string message;
    nlohmann::json data;
};

class AuthService {
public:
    explicit AuthService(AppContext& ctx) : ctx_(ctx) {}

    AuthResult registerCustomer(const nlohmann::json& body);
    AuthResult loginCustomer(const nlohmann::json& body);
    AuthResult loginAdmin(const nlohmann::json& body);
    AuthResult logout(const std::string& token);
    std::optional<Session> getSession(const std::string& token);
    std::optional<Customer> findCustomerById(const std::string& id);
    std::optional<Customer> findCustomerByEmail(const std::string& email);

    // RBAC helper
    bool isAdmin(const std::string& token);
    bool isCustomer(const std::string& token);

private:
    AppContext& ctx_;
    std::string createSession(const std::string& userId, const std::string& role);
};