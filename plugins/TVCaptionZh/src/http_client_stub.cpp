#include "http_client.h"

namespace tvc {

HttpResponse HttpExecute(const HttpRequest&, int) {
    HttpResponse res;
    res.error = "HTTP client is only available on Windows";
    return res;
}

}  // namespace tvc
