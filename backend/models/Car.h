#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct Car {
    std::string id;
    std::string brand;
    std::string model;
    int year = 0;
    std::string category;
    std::string registrationNumber;
    double dailyPrice = 0.0;
    std::string transmission;
    std::string fuelType;
    int seatingCapacity = 0;
    std::string description;
    std::string imagePath;
    bool available = true;

    nlohmann::json toJson() const {
        return {
            {"id", id}, {"brand", brand}, {"model", model}, {"year", year},
            {"category", category}, {"registrationNumber", registrationNumber},
            {"dailyPrice", dailyPrice}, {"transmission", transmission},
            {"fuelType", fuelType}, {"seatingCapacity", seatingCapacity},
            {"description", description}, {"imagePath", imagePath},
            {"available", available}
        };
    }

    static Car fromJson(const nlohmann::json& j) {
        Car c;
        c.id = j.value("id", "");
        c.brand = j.value("brand", "");
        c.model = j.value("model", "");
        c.year = j.value("year", 0);
        c.category = j.value("category", "");
        c.registrationNumber = j.value("registrationNumber", "");
        c.dailyPrice = j.value("dailyPrice", 0.0);
        c.transmission = j.value("transmission", "");
        c.fuelType = j.value("fuelType", "");
        c.seatingCapacity = j.value("seatingCapacity", 0);
        c.description = j.value("description", "");
        c.imagePath = j.value("imagePath", "");
        c.available = j.value("available", true);
        return c;
    }
};