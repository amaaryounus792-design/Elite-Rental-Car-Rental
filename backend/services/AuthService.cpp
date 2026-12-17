#include "AuthService.h"
#include "../storage/FileHandler.h"
#include "../utils/Sha256.h"
#include "../utils/Validation.h"
#include "../utils/Helpers.h"
#include "../dsa/Searching.h"

using json = nlohmann::json;

std::optional<Customer> AuthService::findCustomerByEmail(const std::string& email) {
    auto arr = FileHandler::readArray(ctx_.customersFile());
    std::string target = helpers::toLower(email);
    for (const auto& j : arr) {
        Customer c = Customer::fromJson(j);
        if (helpers::toLower(c.email) == target) return c;
    }
    return std::nullopt;
}

std::optional<Customer> AuthService::findCustomerById(const std::string& id) {
    auto arr = FileHandler::readArray(ctx_.customersFile());
    // Linear search by id (per DSA requirement: linear search for customer lookup)
    int idx = dsa::linearSearch<nlohmann::json>(arr, [&](const json& j){
        return j.value("id", "") == id;
    });
    if (idx < 0) return std::nullopt;
    return Customer::fromJson(arr[idx]);
}

AuthResult AuthService::registerCustomer(const json& body) {
    AuthResult r;
    std::string fullName = validation::trim(body.value("fullName", ""));
    std::string email    = validation::trim(body.value("email", ""));
    std::string phone    = validation::trim(body.value("phone", ""));
    std::string password = body.value("password", "");
    std::string confirm  = body.value("confirmPassword", "");

    if (!validation::isNonEmpty(fullName, 3)) { r.message = "Full name must be at least 3 characters."; return r; }
    if (!validation::isEmail(email))          { r.message = "Invalid email address."; return r; }
    if (!validation::isPhone(phone))          { r.message = "Invalid phone number."; return r; }
    if (password.size() < 6)                  { r.message = "Password must be at least 6 characters."; return r; }
    if (password != confirm)                  { r.message = "Passwords do not match."; return r; }

    if (findCustomerByEmail(email).has_value()) {
        r.httpStatus = 409;
        r.message = "Email already registered.";
        return r;
    }

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto arr = FileHandler::readArray(ctx_.customersFile());

    Customer c;
    c.id = helpers::generateId("CUS");
    c.fullName = fullName;
    c.email = email;
    c.phone = phone;
    c.salt = helpers::generateSalt();
    c.passwordHash = sha256::hashPassword(password, c.salt);
    c.active = true;
    c.createdAt = helpers::today();

    arr.push_back(c.toJson(true)); // include secrets in storage
    if (!FileHandler::writeArray(ctx_.customersFile(), arr)) {
        r.httpStatus = 500; r.message = "Failed to persist customer."; return r;
    }

    r.success = true;
    r.httpStatus = 201;
    r.message = "Registration successful.";
    r.data = c.toJson(false);
    return r;
}

std::string AuthService::createSession(const std::string& userId, const std::string& role) {
    std::string token = helpers::generateToken();
    Session s{token, userId, role, helpers::today()};
    ctx_.sessions[token] = s;
    return token;
}

AuthResult AuthService::loginCustomer(const json& body) {
    AuthResult r;
    std::string email = validation::trim(body.value("email", ""));
    std::string password = body.value("password", "");

    if (!validation::isEmail(email) || password.empty()) {
        r.message = "Invalid credentials."; return r;
    }
    auto c = findCustomerByEmail(email);
    if (!c.has_value()) { r.httpStatus = 401; r.message = "Invalid email or password."; return r; }
    if (!c->active)     { r.httpStatus = 403; r.message = "Account is deactivated."; return r; }

    std::string computed = sha256::hashPassword(password, c->salt);
    if (computed != c->passwordHash) { r.httpStatus = 401; r.message = "Invalid email or password."; return r; }

    std::string token = createSession(c->id, "customer");
    r.success = true; r.httpStatus = 200;
    r.message = "Login successful.";
    r.data = { {"token", token}, {"customer", c->toJson(false)} };
    return r;
}

AuthResult AuthService::loginAdmin(const json& body) {
    AuthResult r;
    std::string username = validation::trim(body.value("username", ""));
    std::string password = body.value("password", "");

    auto doc = FileHandler::readJson(ctx_.adminFile(), json::object());
    std::string storedUser = doc.value("username", "admin");
    std::string storedSalt = doc.value("salt", "");
    std::string storedHash = doc.value("passwordHash", "");

    if (storedSalt.empty() || storedHash.empty()) {
        r.httpStatus = 500;
        r.message = "Admin account not initialized. See docs/README.md.";
        return r;
    }
    std::string computed = sha256::hashPassword(password, storedSalt);
    if (username != storedUser || computed != storedHash) {
        r.httpStatus = 401; r.message = "Invalid admin credentials.";
        return r;
    }

    std::string token = createSession("ADMIN", "admin");
    r.success = true; r.httpStatus = 200;
    r.message = "Admin login successful.";
    r.data = { {"token", token}, {"role", "admin"} };
    return r;
}

AuthResult AuthService::logout(const std::string& token) {
    AuthResult r;
    ctx_.sessions.erase(token);
    r.success = true; r.httpStatus = 200; r.message = "Logged out.";
    return r;
}

std::optional<Session> AuthService::getSession(const std::string& token) {
    auto it = ctx_.sessions.find(token);
    if (it == ctx_.sessions.end()) return std::nullopt;
    return it->second;
}

bool AuthService::isAdmin(const std::string& token) {
    auto s = getSession(token);
    return s.has_value() && s->role == "admin";
}

bool AuthService::isCustomer(const std::string& token) {
    auto s = getSession(token);
    return s.has_value() && s->role == "customer";
}