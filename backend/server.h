#pragma once
#include <string>
#include "services/AppContext.h"

namespace elite {

// Starts the HTTP server on the given port.
// Serves frontend static files from `frontendDir` and persists data to `dataDir`.
void startServer(int port, const std::string& frontendDir, const std::string& dataDir);

} // namespace elite