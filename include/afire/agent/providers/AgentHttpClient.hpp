#pragma once

#include "afire/core/Utf8String.hpp"

namespace Afire {

struct AgentHttpResponse {
    bool ok = false;
    int statusCode = 0;
    Utf8String body;
    Utf8String errorMessage;
};

/**
 * Minimal HTTP/1.1 POST client for OpenAI-compatible chat endpoints (localhost or cloud).
 * Original socket-based implementation — no third-party HTTP library.
 */
class AgentHttpClient {
public:
    [[nodiscard]] static AgentHttpResponse PostJson(
            const char* baseUrl,
            const char* path,
            const char* jsonBody,
            const char* bearerToken,
            int timeoutSeconds = 120);
};

[[nodiscard]] bool AgentHttpExtractChatContent(const Utf8String& responseBody, Utf8String& contentOut);

}  // namespace Afire
