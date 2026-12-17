#include "server.h"
#include "services/AuthService.h"
#include "services/CarService.h"
#include "services/BookingService.h"
#include "services/CustomerService.h"
#include "services/ContactService.h"
#include "storage/FileHandler.h"
#include "utils/Helpers.h"
#include "utils/Sha256.h"

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <functional>

using json = nlohmann::json;

namespace elite {

// ---------- Session token extraction ----------
static std::string extractToken(const httplib::Request& req) {
    // Priority 1: Authorization: Bearer <token>
    auto auth = req.get_header_value("Authorization");
    if (auth.rfind("Bearer ", 0) == 0) return auth.substr(7);
    // Priority 2: Cookie: session=<token>
    auto cookie = req.get_header_value("Cookie");
    std::string key = "session=";
    auto pos = cookie.find(key);
    if (pos != std::string::npos) {
        pos += key.size();
        auto end = cookie.find(';', pos);
        return cookie.substr(pos, end == std::string::npos ? end : end - pos);
    }
    return "";
}

static void setJson(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

static void setAuthCookie(httplib::Response& res, const std::string& token) {
    res.set_header("Set-Cookie", "session=" + token + "; Path=/; HttpOnly; SameSite=Lax");
}

static void clearAuthCookie(httplib::Response& res) {
    res.set_header("Set-Cookie", "session=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax");
}

// ---------- Server startup ----------
void startServer(int port, const std::string& frontendDir, const std::string& dataDir) {
    httplib::Server svr;
    AppContext ctx;
    ctx.dataDir = dataDir;

    // Initialize data files
    FileHandler::initializeDataDirectory(dataDir);

    // Seed admin account if missing
    {
        auto doc = FileHandler::readJson(ctx.adminFile(), json::object());
        if (!doc.contains("passwordHash") ||
            doc["passwordHash"].get<std::string>().empty() ||
            doc["passwordHash"].get<std::string>() == "PLACEHOLDER_RUN_SEED") {
            // Default admin: username "admin", password "admin123"
            std::string salt = helpers::generateSalt();
            doc["username"] = "admin";
            doc["salt"] = salt;
            doc["passwordHash"] = sha256::hashPassword("admin123", salt);
            FileHandler::writeJson(ctx.adminFile(), doc);
            std::cout << "[init] Admin account created. username=admin password=admin123\n";
        }
    }

    // Rebuild pending queue from bookings file
    BookingService bs(ctx);
    bs.rebuildQueueFromPending();

    // Services
    AuthService auth(ctx);
    CarService carSvc(ctx);
    CustomerService customerSvc(ctx);
    ContactService contactSvc(ctx);

    // Serve static frontend
    svr.set_mount_point("/", frontendDir);
    svr.set_mount_point("/admin", frontendDir + "/admin");

    // Error handler for JSON
    svr.set_error_handler([](const httplib::Request&, httplib::Response& res) {
        if (res.status >= 400) {
            json err = { {"success", false}, {"message", "Error " + std::to_string(res.status)} };
            res.set_content(err.dump(), "application/json");
        }
    });

    // ===================== AUTH =====================
    svr.Post("/api/register", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json body = json::parse(req.body);
            auto r = auth.registerCustomer(body);
            setJson(res, r.httpStatus, { {"success", r.success}, {"message", r.message}, {"data", r.data} });
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json body = json::parse(req.body);
            auto r = auth.loginCustomer(body);
            if (r.success) {
                setAuthCookie(res, r.data["token"]);
            }
            setJson(res, r.httpStatus, { {"success", r.success}, {"message", r.message}, {"data", r.data} });
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Post("/api/admin/login", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json body = json::parse(req.body);
            auto r = auth.loginAdmin(body);
            if (r.success) setAuthCookie(res, r.data["token"]);
            setJson(res, r.httpStatus, { {"success", r.success}, {"message", r.message}, {"data", r.data} });
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto r = auth.logout(token);
        clearAuthCookie(res);
        setJson(res, 200, { {"success", true}, {"message", "Logged out."} });
    });

    svr.Get("/api/session", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto s = auth.getSession(token);
        if (!s.has_value()) {
            setJson(res, 401, { {"success", false}, {"message", "Not authenticated."} });
            return;
        }
        json data = { {"role", s->role}, {"userId", s->userId} };
        if (s->role == "customer") {
            auto c = auth.findCustomerById(s->userId);
            if (c.has_value()) data["customer"] = c->toJson(false);
        }
        setJson(res, 200, { {"success", true}, {"data", data} });
    });

    // ===================== CARS (public read) =====================
    svr.Get("/api/cars", [&](const httplib::Request& req, httplib::Response& res) {
        std::string q = req.get_param_value("q");
        std::string category = req.get_param_value("category");
        std::string availability = req.get_param_value("availability");
        double minPrice = 0, maxPrice = 0;
        try { if (req.has_param("minPrice")) minPrice = std::stod(req.get_param_value("minPrice")); } catch(...) {}
        try { if (req.has_param("maxPrice")) maxPrice = std::stod(req.get_param_value("maxPrice")); } catch(...) {}
        std::string sortBy = req.get_param_value("sort");

        auto cars = carSvc.queryCars(q, category, availability, minPrice, maxPrice, sortBy);
        json arr = json::array();
        for (const auto& c : cars) arr.push_back(c.toJson());
        setJson(res, 200, { {"success", true}, {"count", (int)cars.size()}, {"cars", arr} });
    });

    svr.Get(R"(/api/cars/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string id = req.matches[1];
        auto c = carSvc.getCarById(id);
        if (!c.has_value()) {
            setJson(res, 404, { {"success", false}, {"message", "Car not found."} });
            return;
        }
        setJson(res, 200, { {"success", true}, {"car", c->toJson()} });
    });

    // ===================== CARS (admin write) =====================
    svr.Post("/api/cars", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        try {
            json body = json::parse(req.body);
            json r = carSvc.addCar(body);
            setJson(res, r.value("success", false) ? 201 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Put(R"(/api/cars/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        try {
            json body = json::parse(req.body);
            json r = carSvc.updateCar(req.matches[1], body);
            setJson(res, r.value("success", false) ? 200 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Delete(R"(/api/cars/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        json r = carSvc.deleteCar(req.matches[1]);
        setJson(res, r.value("success", false) ? 200 : 400, r);
    });

    // ===================== BOOKINGS =====================
    svr.Post("/api/bookings", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto s = auth.getSession(token);
        if (!s.has_value() || s->role != "customer") {
            setJson(res, 401, { {"success", false}, {"message", "Customer login required."} });
            return;
        }
        try {
            json body = json::parse(req.body);
            json r = bs.createBooking(s->userId, body);
            setJson(res, r.value("success", false) ? 201 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Get("/api/bookings", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto s = auth.getSession(token);
        if (!s.has_value()) { setJson(res, 401, { {"success", false}, {"message", "Login required."} }); return; }

        if (s->role == "admin") {
            auto all = bs.getAllBookings();
            json arr = json::array();
            for (const auto& b : all) arr.push_back(b.toJson());
            setJson(res, 200, { {"success", true}, {"bookings", arr} });
        } else {
            auto mine = bs.getBookingsForCustomer(s->userId);
            json arr = json::array();
            for (const auto& b : mine) arr.push_back(b.toJson());
            setJson(res, 200, { {"success", true}, {"bookings", arr} });
        }
    });

    svr.Get(R"(/api/bookings/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto s = auth.getSession(token);
        if (!s.has_value()) { setJson(res, 401, { {"success", false}, {"message", "Login required."} }); return; }

        auto b = bs.getBookingById(req.matches[1]);
        if (!b.has_value()) { setJson(res, 404, { {"success", false}, {"message", "Booking not found."} }); return; }

        if (s->role != "admin" && b->customerId != s->userId) {
            setJson(res, 403, { {"success", false}, {"message", "Forbidden."} });
            return;
        }
        setJson(res, 200, { {"success", true}, {"booking", b->toJson()} });
    });

    svr.Put(R"(/api/bookings/([A-Za-z0-9\-]+)/status)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        try {
            json body = json::parse(req.body);
            std::string st = body.value("status", "");
            json r = bs.updateStatus(req.matches[1], st);
            setJson(res, r.value("success", false) ? 200 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    svr.Put(R"(/api/bookings/([A-Za-z0-9\-]+)/payment)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        try {
            json body = json::parse(req.body);
            json r = bs.updatePaymentStatus(req.matches[1], body.value("paymentStatus", ""));
            setJson(res, r.value("success", false) ? 200 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    // Customer cancel
    svr.Delete(R"(/api/bookings/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        auto s = auth.getSession(token);
        if (!s.has_value() || s->role != "customer") {
            setJson(res, 401, { {"success", false}, {"message", "Customer login required."} });
            return;
        }
        json r = bs.cancelBooking(req.matches[1], s->userId);
        setJson(res, r.value("success", false) ? 200 : 400, r);
    });

    // ===================== CUSTOMERS (admin) =====================
    svr.Get("/api/customers", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        auto all = customerSvc.getAllCustomers();
        json arr = json::array();
        for (const auto& c : all) arr.push_back(c.toJson(false));
        setJson(res, 200, { {"success", true}, {"customers", arr} });
    });

    svr.Get(R"(/api/customers/([A-Za-z0-9\-]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        auto c = customerSvc.getById(req.matches[1]);
        if (!c.has_value()) { setJson(res, 404, { {"success", false}, {"message", "Customer not found."} }); return; }
        auto bookings = customerSvc.getCustomerBookings(c->id);
        setJson(res, 200, { {"success", true}, {"customer", c->toJson(false)}, {"bookings", bookings} });
    });

    svr.Put(R"(/api/customers/([A-Za-z0-9\-]+)/status)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        try {
            json body = json::parse(req.body);
            bool active = body.value("active", true);
            json r = customerSvc.setActiveStatus(req.matches[1], active);
            setJson(res, r.value("success", false) ? 200 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    // ===================== DASHBOARD =====================
    svr.Get("/api/admin/dashboard", [&](const httplib::Request& req, httplib::Response& res) {
        std::string token = extractToken(req);
        if (!auth.isAdmin(token)) { setJson(res, 403, { {"success", false}, {"message", "Admin required."} }); return; }
        setJson(res, 200, { {"success", true}, {"stats", customerSvc.dashboardStats()} });
    });

    // ===================== CONTACT =====================
    svr.Post("/api/contact", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json body = json::parse(req.body);
            json r = contactSvc.submitMessage(body);
            setJson(res, r.value("success", false) ? 201 : 400, r);
        } catch (std::exception& e) {
            setJson(res, 400, { {"success", false}, {"message", std::string("Bad JSON: ") + e.what()} });
        }
    });

    std::cout << "\n====================================================\n";
    std::cout << "  ELITE RENTAL CAR RENTAL — C++ Backend\n";
    std::cout << "  Listening on   : http://localhost:" << port << "\n";
    std::cout << "  Website        : http://localhost:" << port << "/\n";
    std::cout << "  Admin Panel    : http://localhost:" << port << "/admin/\n";
    std::cout << "  Data directory : " << dataDir << "\n";
    std::cout << "  Default admin  : admin / admin123 (change in data/admin.json)\n";
    std::cout << "====================================================\n\n";

    svr.listen("127.0.0.1", port);
}

} // namespace elite