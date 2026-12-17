#include "CustomerService.h"
#include "../storage/FileHandler.h"
#include "../services/BookingService.h"
#include "../dsa/Searching.h"
#include "CarService.h"
#include "../utils/Helpers.h"

using json = nlohmann::json;

std::vector<Customer> CustomerService::getAllCustomers() {
    auto arr = FileHandler::readArray(ctx_.customersFile());
    std::vector<Customer> out;
    for (const auto& j : arr) out.push_back(Customer::fromJson(j));
    return out;
}

std::optional<Customer> CustomerService::getById(const std::string& id) {
    auto all = getAllCustomers();
    int idx = dsa::linearSearch<Customer>(all, [&](const Customer& c){ return c.id == id; });
    if (idx < 0) return std::nullopt;
    return all[idx];
}

std::vector<json> CustomerService::getCustomerBookings(const std::string& customerId) {
    BookingService bs(ctx_);
    auto bookings = bs.getBookingsForCustomer(customerId);
    std::vector<json> out;
    for (const auto& b : bookings) out.push_back(b.toJson());
    return out;
}

json CustomerService::setActiveStatus(const std::string& id, bool active) {
    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto all = getAllCustomers();
    int idx = dsa::linearSearch<Customer>(all, [&](const Customer& c){ return c.id == id; });
    if (idx < 0) return { {"success", false}, {"message", "Customer not found."} };
    all[idx].active = active;

    std::vector<json> arr;
    for (const auto& c : all) arr.push_back(c.toJson(true));
    if (!FileHandler::writeArray(ctx_.customersFile(), arr))
        return { {"success", false}, {"message", "Failed to save."} };

    ctx_.adminStack.push(std::string(active ? "CUSTOMER_ACTIVATED | " : "CUSTOMER_DEACTIVATED | ") + id);
    return { {"success", true}, {"message", "Customer status updated."}, {"customer", all[idx].toJson(false)} };
}

json CustomerService::dashboardStats() {
    CarService carSvc(ctx_);
    auto cars = carSvc.getAllCars();
    int totalCars = (int)cars.size(), availableCars = 0;
    for (const auto& c : cars) if (c.available) ++availableCars;

    auto customers = getAllCustomers();
    int totalCustomers = (int)customers.size();

    BookingService bs(ctx_);
    auto bookings = bs.getAllBookings();
    int totalBookings = (int)bookings.size();
    int pending = 0, approved = 0, completed = 0;
    double totalRevenue = 0.0;
    for (const auto& b : bookings) {
        if (b.status == "Pending") ++pending;
        if (b.status == "Approved") ++approved;
        if (b.status == "Completed") ++completed;
        if (b.status == "Approved" || b.status == "Completed") totalRevenue += b.totalPrice;
    }

    // Recent bookings (latest 5)
    std::vector<Booking> recent = bookings;
    std::sort(recent.begin(), recent.end(),
              [](const Booking& a, const Booking& b){ return a.createdAt > b.createdAt; });
    if (recent.size() > 5) recent.resize(5);

    // Recent customers (latest 5)
    std::vector<Customer> recentCust = customers;
    std::sort(recentCust.begin(), recentCust.end(),
              [](const Customer& a, const Customer& b){ return a.createdAt > b.createdAt; });
    if (recentCust.size() > 5) recentCust.resize(5);

    json recentB = json::array();
    for (const auto& b : recent) recentB.push_back(b.toJson());
    json recentC = json::array();
    for (const auto& c : recentCust) recentC.push_back(c.toJson(false));

    json activity = json::array();
    for (const auto& a : ctx_.activity.traverse(10))
        activity.push_back({ {"id", a.id}, {"description", a.description}, {"timestamp", a.timestamp} });

    json stackView = json::array();
    for (const auto& s : ctx_.adminStack.display()) stackView.push_back(s);

    json qView = json::array();
    for (const auto& id : ctx_.pendingQueue.snapshot()) qView.push_back(id);

    return {
        {"totalCars", totalCars},
        {"availableCars", availableCars},
        {"unavailableCars", totalCars - availableCars},
        {"totalCustomers", totalCustomers},
        {"totalBookings", totalBookings},
        {"pendingBookings", pending},
        {"approvedBookings", approved},
        {"completedBookings", completed},
        {"totalRevenue", totalRevenue},
        {"recentBookings", recentB},
        {"recentCustomers", recentC},
        {"activity", activity},
        {"pendingQueue", qView},
        {"adminOperationStack", stackView}
    };
}