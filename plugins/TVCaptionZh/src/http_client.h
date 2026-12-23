#pragma once

#include "translate_api.h"

#include <string>

namespace tvc {

struct HttpResponse {
    int status = 0;
    int retryAfterSec = 0;
    std::string body;
    std::string error;
};

// timeoutMs applies to the whole request. TLS is handled by WinHTTP on Windows
// and by a plain failure stub elsewhere (unit tests do not need the network).
HttpResponse HttpExecute(const HttpRequest& req, int timeoutMs);

}  // namespace tvc
