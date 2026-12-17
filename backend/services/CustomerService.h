#pragma once
#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>
#include "../models/Customer.h"
#include "AppContext.h"

class CustomerService {
public:
    explicit CustomerService(AppContext& ctx) : ctx_(ctx) {}

    std::vector<Customer> getAllCustomers();
    std::optional<Customer> getById(const std::string& id);
    std::vector<nlohmann::json> getCustomerBookings(const std::string& customerId);

    // Admin: activate/deactivate
    nlohmann::json setActiveStatus(const std::string& id, bool active);

    // Stats
    nlohmann::json dashboardStats();

private:
    AppContext& ctx_;
};