#include "BookingService.h"
#include "../storage/FileHandler.h"
#include "../services/CarService.h"
#include "../services/AuthService.h"
#include "../utils/Validation.h"
#include "../utils/Helpers.h"
#include "../dsa/Searching.h"
#include "../dsa/Sorting.h"

using json = nlohmann::json;

bool BookingService::validateDates(const std::string& pickup, const std::string& ret, std::string& err) {
    if (!validation::isDate(pickup)) { err = "Invalid pickup date (YYYY-MM-DD)."; return false; }
    if (!validation::isDate(ret))    { err = "Invalid return date (YYYY-MM-DD)."; return false; }
    if (pickup < helpers::today())   { err = "Pickup date cannot be in the past."; return false; }
    if (ret <= pickup)               { err = "Return date must be after pickup date."; return false; }
    long days = helpers::daysBetween(pickup, ret);
    if (days < 1 || days > 365)      { err = "Rental period must be 1-365 days."; return false; }
    return true;
}

std::vector<Booking> BookingService::getAllBookings() {
    auto arr = FileHandler::readArray(ctx_.bookingsFile());
    std::vector<Booking> out;
    for (const auto& j : arr) out.push_back(Booking::fromJson(j));
    return out;
}

std::vector<Booking> BookingService::getBookingsForCustomer(const std::string& customerId) {
    auto all = getAllBookings();
    std::vector<Booking> out;
    for (const auto& b : all) if (b.customerId == customerId) out.push_back(b);
    // Sort by pickup date descending (most recent first) using insertion sort
    dsa::insertionSort<Booking>(out, [](const Booking& a, const Booking& b){
        return a.pickupDate > b.pickupDate;
    });
    return out;
}

std::optional<Booking> BookingService::getBookingById(const std::string& id) {
    auto all = getAllBookings();
    int idx = dsa::linearSearch<Booking>(all, [&](const Booking& b){ return b.id == id; });
    if (idx < 0) return std::nullopt;
    return all[idx];
}

bool BookingService::saveAll(const std::vector<Booking>& bookings) {
    std::vector<json> arr;
    for (const auto& b : bookings) arr.push_back(b.toJson());
    return FileHandler::writeArray(ctx_.bookingsFile(), arr);
}

bool BookingService::hasOverlap(const std::string& carId,
                                const std::string& pickup, const std::string& returnDate,
                                const std::string& excludeBookingId) {
    auto all = getAllBookings();
    for (const auto& b : all) {
        if (b.carId != carId) continue;
        if (b.id == excludeBookingId) continue;
        if (b.status != "Approved") continue;
        // [pickup, return) half-open intervals
        if (pickup < b.returnDate && b.pickupDate < returnDate) return true;
    }
    return false;
}

json BookingService::createBooking(const std::string& customerId, const json& body) {
    // Fetch customer
    AuthService auth(ctx_);
    auto cust = auth.findCustomerById(customerId);
    if (!cust.has_value()) return { {"success", false}, {"message", "Customer not found."} };
    if (!cust->active)     return { {"success", false}, {"message", "Account is deactivated."} };

    std::string carId = body.value("carId", "");
    std::string pickup = body.value("pickupDate", "");
    std::string ret = body.value("returnDate", "");
    std::string pickupLoc = validation::trim(body.value("pickupLocation", ""));
    std::string returnLoc = validation::trim(body.value("returnLocation", ""));

    std::string err;
    if (!validateDates(pickup, ret, err)) return { {"success", false}, {"message", err} };
    if (pickupLoc.empty() || returnLoc.empty())
        return { {"success", false}, {"message", "Pickup and return locations are required."} };

    CarService carSvc(ctx_);
    auto carOpt = carSvc.getCarById(carId);
    if (!carOpt.has_value()) return { {"success", false}, {"message", "Car not found."} };
    Car car = *carOpt;
    if (!car.available)      return { {"success", false}, {"message", "Car is currently unavailable."} };
    if (hasOverlap(carId, pickup, ret))
        return { {"success", false}, {"message", "Car is already booked for those dates."} };

    long days = helpers::daysBetween(pickup, ret);
    double total = days * car.dailyPrice;

    Booking b;
    b.id = helpers::generateId("BKG");
    b.customerId = cust->id;
    b.customerName = cust->fullName;
    b.customerEmail = cust->email;
    b.customerPhone = cust->phone;
    b.carId = car.id;
    b.carBrand = car.brand;
    b.carModel = car.model;
    b.carImage = car.imagePath;
    b.pickupDate = pickup;
    b.returnDate = ret;
    b.rentalDays = (int)days;
    b.dailyPrice = car.dailyPrice;
    b.totalPrice = total;
    b.pickupLocation = pickupLoc;
    b.returnLocation = returnLoc;
    b.status = "Pending";
    b.paymentStatus = "Unpaid";
    b.createdAt = helpers::today();

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto all = getAllBookings();
    all.push_back(b);
    if (!saveAll(all)) return { {"success", false}, {"message", "Failed to save booking."} };

    ctx_.pendingQueue.enqueue(b.id);
    ctx_.activity.insertHead(b.id, "Booking created: " + b.carBrand + " " + b.carModel, b.createdAt);

    return { {"success", true}, {"message", "Booking created (Pending approval)."}, {"booking", b.toJson()} };
}

json BookingService::updateStatus(const std::string& id, const std::string& newStatus) {
    static const std::vector<std::string> valid = {"Pending","Approved","Rejected","Cancelled","Completed"};
    if (std::find(valid.begin(), valid.end(), newStatus) == valid.end())
        return { {"success", false}, {"message", "Invalid status."} };

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto all = getAllBookings();
    int idx = dsa::linearSearch<Booking>(all, [&](const Booking& b){ return b.id == id; });
    if (idx < 0) return { {"success", false}, {"message", "Booking not found."} };

    Booking& b = all[idx];

    // On approval, re-check overlap
    if (newStatus == "Approved") {
        if (hasOverlap(b.carId, b.pickupDate, b.returnDate, b.id))
            return { {"success", false}, {"message", "Cannot approve: overlapping approved booking exists."} };
    }

    b.status = newStatus;
    if (newStatus != "Pending") ctx_.pendingQueue.remove(b.id);

    if (!saveAll(all)) return { {"success", false}, {"message", "Failed to save."} };
    ctx_.adminStack.push("BOOKING_" + newStatus + " | " + b.id);
    ctx_.activity.insertHead(b.id, "Booking " + newStatus + ": " + b.carBrand + " " + b.carModel, helpers::today());

    return { {"success", true}, {"message", "Status updated."}, {"booking", b.toJson()} };
}

json BookingService::updatePaymentStatus(const std::string& id, const std::string& newPS) {
    static const std::vector<std::string> valid = {"Unpaid","Paid","Refunded"};
    if (std::find(valid.begin(), valid.end(), newPS) == valid.end())
        return { {"success", false}, {"message", "Invalid payment status."} };

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto all = getAllBookings();
    int idx = dsa::linearSearch<Booking>(all, [&](const Booking& b){ return b.id == id; });
    if (idx < 0) return { {"success", false}, {"message", "Booking not found."} };

    all[idx].paymentStatus = newPS;
    if (!saveAll(all)) return { {"success", false}, {"message", "Failed to save."} };
    ctx_.adminStack.push("PAYMENT_" + newPS + " | " + id);
    return { {"success", true}, {"message", "Payment status updated."}, {"booking", all[idx].toJson()} };
}

json BookingService::cancelBooking(const std::string& id, const std::string& customerId) {
    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto all = getAllBookings();
    int idx = dsa::linearSearch<Booking>(all, [&](const Booking& b){ return b.id == id; });
    if (idx < 0) return { {"success", false}, {"message", "Booking not found."} };

    Booking& b = all[idx];
    if (b.customerId != customerId)
        return { {"success", false}, {"message", "You can only cancel your own bookings."} };
    if (b.status == "Cancelled" || b.status == "Rejected" || b.status == "Completed")
        return { {"success", false}, {"message", "This booking cannot be cancelled."} };

    b.status = "Cancelled";
    if (b.paymentStatus == "Paid") b.paymentStatus = "Refunded";

    if (!saveAll(all)) return { {"success", false}, {"message", "Failed to save."} };
    ctx_.pendingQueue.remove(b.id);
    ctx_.adminStack.push("BOOKING_CANCELLED_BY_CUSTOMER | " + id);
    return { {"success", true}, {"message", "Booking cancelled."}, {"booking", b.toJson()} };
}

void BookingService::rebuildQueueFromPending() {
    ctx_.pendingQueue.clear();
    auto all = getAllBookings();
    // Stable order: earliest pending first
    std::vector<Booking> pending;
    for (const auto& b : all) if (b.status == "Pending") pending.push_back(b);
    std::sort(pending.begin(), pending.end(),
              [](const Booking& a, const Booking& b){ return a.createdAt < b.createdAt; });
    for (const auto& b : pending) ctx_.pendingQueue.enqueue(b.id);
}