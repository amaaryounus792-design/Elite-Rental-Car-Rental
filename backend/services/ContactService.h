#pragma once
#include <string>
#include <nlohmann/json.hpp>
#include "AppContext.h"

class ContactService {
public:
    explicit ContactService(AppContext& ctx) : ctx_(ctx) {}
    nlohmann::json submitMessage(const nlohmann::json& body);

private:
    AppContext& ctx_;
};