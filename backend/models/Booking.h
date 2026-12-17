#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct Booking {
    std::string id;
    std::string customerId;
    std::string customerName;
    std::string customerEmail;
    std::string customerPhone;
    std::string carId;
    std::string carBrand;
    std::string carModel;
    std::string carImage;
    std::string pickupDate;
    std::string returnDate;
    int rentalDays = 0;
    double dailyPrice = 0.0;
    double totalPrice = 0.0;
    std::string pickupLocation;
    std::string returnLocation;
    std::string status = "Pending";      // Pending|Approved|Rejected|Cancelled|Completed
    std::string paymentStatus = "Unpaid"; // Unpaid|Paid|Refunded
    std::string createdAt;

    nlohmann::json toJson() const {
        return {
            {"id", id}, {"customerId", customerId}, {"customerName", customerName},
            {"customerEmail", customerEmail}, {"customerPhone", customerPhone},
            {"carId", carId}, {"carBrand", carBrand}, {"carModel", carModel},
            {"carImage", carImage}, {"pickupDate", pickupDate}, {"returnDate", returnDate},
            {"rentalDays", rentalDays}, {"dailyPrice", dailyPrice},
            {"totalPrice", totalPrice}, {"pickupLocation", pickupLocation},
            {"returnLocation", returnLocation}, {"status", status},
            {"paymentStatus", paymentStatus}, {"createdAt", createdAt}
        };
    }

    static Booking fromJson(const nlohmann::json& j) {
        Booking b;
        b.id = j.value("id", "");
        b.customerId = j.value("customerId", "");
        b.customerName = j.value("customerName", "");
        b.customerEmail = j.value("customerEmail", "");
        b.customerPhone = j.value("customerPhone", "");
        b.carId = j.value("carId", "");
        b.carBrand = j.value("carBrand", "");
        b.carModel = j.value("carModel", "");
        b.carImage = j.value("carImage", "");
        b.pickupDate = j.value("pickupDate", "");
        b.returnDate = j.value("returnDate", "");
        b.rentalDays = j.value("rentalDays", 0);
        b.dailyPrice = j.value("dailyPrice", 0.0);
        b.totalPrice = j.value("totalPrice", 0.0);
        b.pickupLocation = j.value("pickupLocation", "");
        b.returnLocation = j.value("returnLocation", "");
        b.status = j.value("status", "Pending");
        b.paymentStatus = j.value("paymentStatus", "Unpaid");
        b.createdAt = j.value("createdAt", "");
        return b;
    }
};