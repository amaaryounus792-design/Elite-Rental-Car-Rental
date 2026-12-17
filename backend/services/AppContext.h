#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include "../dsa/Queue.h"
#include "../dsa/Stack.h"
#include "../dsa/LinkedList.h"

struct Session {
    std::string token;
    std::string userId;      // customer id or "ADMIN"
    std::string role;        // "customer" or "admin"
    std::string createdAt;
};

struct AppContext {
    std::string dataDir = "data";
    std::mutex mtx;                            // protects shared state below

    std::unordered_map<std::string, Session> sessions; // token -> Session
    dsa::BookingQueue pendingQueue;            // FIFO of pending booking ids
    dsa::OperationStack adminStack;            // admin operations history
    dsa::ActivityList activity;                // recent activity (linked list)

    std::string carsFile() const { return dataDir + "/cars.json"; }
    std::string customersFile() const { return dataDir + "/customers.json"; }
    std::string bookingsFile() const { return dataDir + "/bookings.json"; }
    std::string contactsFile() const { return dataDir + "/contact_messages.json"; }
    std::string adminFile() const { return dataDir + "/admin.json"; }
    std::string activityFile() const { return dataDir + "/activity.json"; }
};