#pragma once
#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>
#include "../models/Booking.h"
#include "AppContext.h"

class BookingService {
public:
    explicit BookingService(AppContext& ctx) : ctx_(ctx) {}

    // Create a booking (customer).
    nlohmann::json createBooking(const std::string& customerId, const nlohmann::json& body);

    // List helpers
    std::vector<Booking> getAllBookings();
    std::vector<Booking> getBookingsForCustomer(const std::string& customerId);
    std::optional<Booking> getBookingById(const std::string& id);

    // Admin actions
    nlohmann::json updateStatus(const std::string& id, const std::string& newStatus);
    nlohmann::json updatePaymentStatus(const std::string& id, const std::string& newPaymentStatus);

    // Customer cancel
    nlohmann::json cancelBooking(const std::string& id, const std::string& customerId);

    // Availability: does this car already have an Approved booking overlapping [pickup, return)?
    bool hasOverlap(const std::string& carId,
                    const std::string& pickup, const std::string& returnDate,
                    const std::string& excludeBookingId = "");

    void rebuildQueueFromPending();

private:
    AppContext& ctx_;
    bool saveAll(const std::vector<Booking>& bookings);
    bool validateDates(const std::string& pickup, const std::string& ret, std::string& err);
};