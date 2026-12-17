#pragma once
#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>
#include "../models/Car.h"
#include "AppContext.h"

class CarService {
public:
    explicit CarService(AppContext& ctx) : ctx_(ctx) {}

    std::vector<Car> getAllCars();
    std::optional<Car> getCarById(const std::string& id);   // uses binary search on sorted copy

    // Query: search + filter + sort
    std::vector<Car> queryCars(const std::string& q,
                               const std::string& category,
                               const std::string& availability,
                               double minPrice, double maxPrice,
                               const std::string& sortBy);

    nlohmann::json addCar(const nlohmann::json& body);
    nlohmann::json updateCar(const std::string& id, const nlohmann::json& body);
    nlohmann::json deleteCar(const std::string& id);

    bool hasActiveBookings(const std::string& carId);

    static bool validateCarPayload(const nlohmann::json& body, std::string& err);

private:
    AppContext& ctx_;
    bool saveAll(const std::vector<Car>& cars);
};