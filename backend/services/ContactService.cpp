#include "ContactService.h"
#include "../storage/FileHandler.h"
#include "../utils/Validation.h"
#include "../utils/Helpers.h"

using json = nlohmann::json;

json ContactService::submitMessage(const json& body) {
    std::string name = validation::trim(body.value("name", ""));
    std::string email = validation::trim(body.value("email", ""));
    std::string subject = validation::trim(body.value("subject", ""));
    std::string message = validation::trim(body.value("message", ""));

    if (!validation::isNonEmpty(name, 2)) return { {"success", false}, {"message", "Name is required."} };
    if (!validation::isEmail(email))      return { {"success", false}, {"message", "Invalid email."} };
    if (!validation::isNonEmpty(subject, 2)) return { {"success", false}, {"message", "Subject is required."} };
    if (!validation::isNonEmpty(message, 5)) return { {"success", false}, {"message", "Message is too short."} };

    std::lock_guard<std::mutex> lock(ctx_.mtx);
    auto arr = FileHandler::readArray(ctx_.contactsFile());
    arr.push_back({
        {"id", helpers::generateId("MSG")},
        {"name", name}, {"email", email}, {"subject", subject},
        {"message", message}, {"createdAt", helpers::today()}
    });
    if (!FileHandler::writeArray(ctx_.contactsFile(), arr))
        return { {"success", false}, {"message", "Failed to save message."} };

    return { {"success", true}, {"message", "Thank you! We will contact you soon."} };
}