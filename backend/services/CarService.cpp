#include "CarService.h"
#include "../storage/FileHandler.h"
#include "../utils/Validation.h"
#include "../utils/Helpers.h"
#include "../dsa/Searching.h"
#include "../dsa/Sorting.h"

using json = nlohmann::json;

std::vector<Car> CarService::getAllCars() {
    auto arr = FileHandler::readArray(ctx_.carsFile());
    std::vector<Car> out;
    out.reserve(arr.size());
    for (const auto& j : arr) out.push_back(Car::fromJson(j));
    return out;
}

bool CarService::saveAll(const std::vector<Car>& cars) {
    std::vector<json> arr;
    arr.reserve(cars.size());
    for (const auto& c : cars) arr.push_back(c.toJson());
    return FileHandler::writeArray(ctx_.carsFile(), arr);
}

std::optional<Car> CarService::getCarById(const std::string& id) {
    auto cars = getAllCars();
    // Binary search requires sorted array by id
    dsa::sortCarsById(cars);
    int idx = dsa::binarySearchCarById(cars, id);
    if (idx < 0) return std::nullopt;
    return cars[idx];
}

std::vector<Car> CarService::queryCars(const std::string& q,
                                       const std::string& category,
                                       const std::string& availability,
                                       double minPrice, double maxPrice,
                                       const std::string& sortBy) {
    auto cars = getAllCars();

    // Filter
    std::vector<Car> filtered;
    std::string ql = helpers::toLower(q);
    for (const auto& c : cars) {
        if (!ql.empty()) {
            std::string hay = helpers::toLower(c.brand + " " + c.model);
            if (hay.find(ql) == std::string::npos) continue;
        }
        if (!category.empty() && helpers::toLower(c.category) != helpers::toLower(category)) continue;
        if (availability == "available" && !c.available) continue;
        if (availability == "unavailable" && c.available) continue;
        if (minPrice > 0 && c.dailyPrice < minPrice) continue;
        if (maxPrice > 0 && c.dailyPrice > maxPrice) continue;
        filtered.push_back(c);
    }

    // Sort (DSA-mandated algorithms)
    if (sortBy == "price_asc") {
        dsa::bubbleSort<Car>(filtered, [](const Car& a, const Car& b){ return a.dailyPrice < b.dailyPrice; });
    } else if (sortBy == "price_desc") {
        dsa::selectionSort<Car>(filtered, [](const Car& a, const Car& b){ return a.dailyPrice > b.dailyPrice; });
    } else if (sortBy == "name") {
        dsa::insertionSort<Car>(filtered, [](const Car& a, const Car& b){
            return helpers::toLower(a.brand + a.model) < helpers::toLower(b.brand + b.model);
        });
    }

    return filtered;
}

bool CarService::validateCarPayload(const json& body, std::string& err) {
    if (!validation::isNonEmpty(body.value("brand", ""), 1))  { err = "Brand is required."; return false; }
    if (!validation::isNonEmpty(body.value("model", ""), 1))  { err = "Model is required."; return false; }
    int year = body.value("year", 0);
    if (year < 1980 || year > 2100) { err = "Invalid manufacturing year."; return false; }
    if (!validation::isNonEmpty(body.value("category", ""), 1)) { err = "Category is required."; return false; }
    if (!validation::isNonEmpty(body.value("registrationNumber", ""), 1)) { err = "Registration number required."; return false; }
    double price = body.value("dailyPrice", 0.0);
    if (price <= 0) { err = "Daily price must be positive."; return false; }
    if (!validation::isNonEmpty(body.value("transmission", ""), 1)) { err = "Transmission required."; return false; }
    if (!validation::isNonEmpty(body.value("fuelType", ""), 1)) { err = "Fuel type required."; return false; }
    int seats = body.value("seatingCapacity", 0);
    if (seats < 1 || seats > 20) { err = "Seating capacity must be 1-20."; return false; }
    return true;
}

json CarService::addCar(const json& body) {
    std::string err;
    if (!validateCarPayload(body, err)) return { {"success", false}, {"message", err} };

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto cars = getAllCars();

    // Unique registration number check (linear search)
    int dup = dsa::linearSearch<Car>(cars, [&](const Car& c){
        return helpers::toLower(c.registrationNumber) == helpers::toLower(body.value("registrationNumber", ""));
    });
    if (dup >= 0) return { {"success", false}, {"message", "Registration number already exists."} };

    Car c;
    c.id = helpers::generateId("CAR");
    c.brand = validation::trim(body.value("brand", ""));
    c.model = validation::trim(body.value("model", ""));
    c.year = body.value("year", 0);
    c.category = validation::trim(body.value("category", ""));
    c.registrationNumber = validation::trim(body.value("registrationNumber", ""));
    c.dailyPrice = body.value("dailyPrice", 0.0);
    c.transmission = body.value("transmission", "");
    c.fuelType = body.value("fuelType", "");
    c.seatingCapacity = body.value("seatingCapacity", 0);
    c.description = body.value("description", "");
    c.imagePath = body.value("imagePath", "assets/images/car1.jpg");
    c.available = body.value("available", true);

    cars.push_back(c);
    if (!saveAll(cars)) return { {"success", false}, {"message", "Failed to save."} };

    ctx_.adminStack.push("CAR_ADDED | " + c.id);
    return { {"success", true}, {"message", "Car added."}, {"car", c.toJson()} };
}

json CarService::updateCar(const std::string& id, const json& body) {
    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto cars = getAllCars();
    int idx = dsa::linearSearch<Car>(cars, [&](const Car& c){ return c.id == id; });
    if (idx < 0) return { {"success", false}, {"message", "Car not found."} };

    Car& c = cars[idx];
    if (body.contains("brand")) c.brand = validation::trim(body["brand"]);
    if (body.contains("model")) c.model = validation::trim(body["model"]);
    if (body.contains("year")) c.year = body["year"];
    if (body.contains("category")) c.category = validation::trim(body["category"]);
    if (body.contains("registrationNumber")) c.registrationNumber = validation::trim(body["registrationNumber"]);
    if (body.contains("dailyPrice")) c.dailyPrice = body["dailyPrice"];
    if (body.contains("transmission")) c.transmission = body["transmission"];
    if (body.contains("fuelType")) c.fuelType = body["fuelType"];
    if (body.contains("seatingCapacity")) c.seatingCapacity = body["seatingCapacity"];
    if (body.contains("description")) c.description = body["description"];
    if (body.contains("imagePath")) c.imagePath = body["imagePath"];
    if (body.contains("available")) c.available = body["available"];

    // Re-validate
    json full = c.toJson();
    std::string err;
    if (!validateCarPayload(full, err)) return { {"success", false}, {"message", err} };

    if (!saveAll(cars)) return { {"success", false}, {"message", "Failed to save."} };
    ctx_.adminStack.push("CAR_UPDATED | " + c.id);
    return { {"success", true}, {"message", "Car updated."}, {"car", c.toJson()} };
}

bool CarService::hasActiveBookings(const std::string& carId) {
    auto bookings = FileHandler::readArray(ctx_.bookingsFile());
    for (const auto& b : bookings) {
        if (b.value("carId", "") == carId) {
            std::string st = b.value("status", "");
            if (st == "Pending" || st == "Approved") return true;
        }
    }
    return false;
}

json CarService::deleteCar(const std::string& id) {
    std::lock_guard<std::mutex> lock(ctx_.mtx);
    if (hasActiveBookings(id))
        return { {"success", false}, {"message", "Cannot delete: car has active bookings."} };

    auto cars = getAllCars();
    auto it = std::remove_if(cars.begin(), cars.end(),
                             [&](const Car& c){ return c.id == id; });
    if (it == cars.end()) return { {"success", false}, {"message", "Car not found."} };
    cars.erase(it, cars.end());

    if (!saveAll(cars)) return { {"success", false}, {"message", "Failed to save."} };
    ctx_.adminStack.push("CAR_DELETED | " + id);
    return { {"success", true}, {"message", "Car deleted."} };
}