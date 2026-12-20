#include "afire/agent/providers/AgentHttpClient.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace Afire {
namespace {

struct ParsedUrl {
    bool ok = false;
    bool https = false;
    std::string host;
    int port = 80;
    std::string path;
};

[[nodiscard]] ParsedUrl ParseUrl(const char* baseUrl, const char* path) {
    ParsedUrl out{};
    if (baseUrl == nullptr || baseUrl[0] == '\0') {
        return out;
    }
    std::string url(baseUrl);
    std::string usePath = (path != nullptr && path[0] != '\0') ? path : "/";
    if (url.rfind("https://", 0) == 0) {
        out.https = true;
        out.port = 443;
        url = url.substr(8);
    } else if (url.rfind("http://", 0) == 0) {
        out.port = 80;
        url = url.substr(7);
    } else {
        return out;
    }
    const auto slash = url.find('/');
    std::string hostPort = slash == std::string::npos ? url : url.substr(0, slash);
    if (slash != std::string::npos && usePath == "/") {
        usePath = url.substr(slash);
    }
    const auto colon = hostPort.find(':');
    if (colon == std::string::npos) {
        out.host = hostPort;
    } else {
        out.host = hostPort.substr(0, colon);
        out.port = std::atoi(hostPort.substr(colon + 1).c_str());
    }
    out.path = usePath;
    out.ok = !out.host.empty();
    return out;
}

[[nodiscard]] bool ExtractJsonStringField(const std::string& json, const char* key, std::string& valueOut) {
    const std::string needle = std::string("\"") + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) {
        return false;
    }
    pos = json.find(':', pos);
    if (pos == std::string::npos) {
        return false;
    }
    pos = json.find('"', pos);
    if (pos == std::string::npos) {
        return false;
    }
    ++pos;
    std::string value;
    while (pos < json.size()) {
        const char c = json[pos++];
        if (c == '\\' && pos < json.size()) {
            const char n = json[pos++];
            if (n == 'n') {
                value.push_back('\n');
            } else if (n == 't') {
                value.push_back('\t');
            } else if (n == '"') {
                value.push_back('"');
            } else if (n == '\\') {
                value.push_back('\\');
            } else {
                value.push_back(n);
            }
            continue;
        }
        if (c == '"') {
            valueOut = value;
            return true;
        }
        value.push_back(c);
    }
    return false;
}

}  // namespace

AgentHttpResponse AgentHttpClient::PostJson(
        const char* baseUrl,
        const char* path,
        const char* jsonBody,
        const char* bearerToken,
        const int timeoutSeconds) {
    AgentHttpResponse response{};
    const ParsedUrl url = ParseUrl(baseUrl, path);
    if (!url.ok) {
        response.errorMessage = Utf8String("Invalid base URL");
        return response;
    }
    if (url.https) {
        // TLS not implemented in-tree; cloud HTTPS can use a TLS-terminated proxy or plain HTTP endpoint.
        // Callers targeting https:// receive a clear error rather than a silent stub success.
        response.errorMessage = Utf8String(
                "AgentHttpClient: HTTPS not linked; use http:// endpoint or a local TLS proxy");
        return response;
    }

#if defined(_WIN32)
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        response.errorMessage = Utf8String("WSAStartup failed");
        return response;
    }
#endif

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* result = nullptr;
    const std::string portStr = std::to_string(url.port);
    if (getaddrinfo(url.host.c_str(), portStr.c_str(), &hints, &result) != 0 || result == nullptr) {
        response.errorMessage = Utf8String("DNS lookup failed");
#if defined(_WIN32)
        WSACleanup();
#endif
        return response;
    }

    int sock = -1;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        sock = static_cast<int>(::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol));
        if (sock < 0) {
            continue;
        }
        if (::connect(sock, rp->ai_addr, static_cast<socklen_t>(rp->ai_addrlen)) == 0) {
            break;
        }
#if defined(_WIN32)
        closesocket(sock);
#else
        ::close(sock);
#endif
        sock = -1;
    }
    freeaddrinfo(result);
    if (sock < 0) {
        response.errorMessage = Utf8String("Connect failed");
#if defined(_WIN32)
        WSACleanup();
#endif
        return response;
    }

    const char* body = jsonBody != nullptr ? jsonBody : "{}";
    const std::size_t bodyLen = std::strlen(body);
    std::string req;
    req.reserve(512 + bodyLen);
    req += "POST ";
    req += url.path;
    req += " HTTP/1.1\r\nHost: ";
    req += url.host;
    req += "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: ";
    req += std::to_string(bodyLen);
    req += "\r\n";
    if (bearerToken != nullptr && bearerToken[0] != '\0') {
        req += "Authorization: Bearer ";
        req += bearerToken;
        req += "\r\n";
    }
    req += "\r\n";
    req.append(body, bodyLen);

    (void)timeoutSeconds;
    const char* sendPtr = req.data();
    std::size_t remaining = req.size();
    while (remaining > 0) {
#if defined(_WIN32)
        const int n = ::send(sock, sendPtr, static_cast<int>(remaining), 0);
#else
        const ssize_t n = ::send(sock, sendPtr, remaining, 0);
#endif
        if (n <= 0) {
            response.errorMessage = Utf8String("Send failed");
#if defined(_WIN32)
            closesocket(sock);
            WSACleanup();
#else
            ::close(sock);
#endif
            return response;
        }
        sendPtr += n;
        remaining -= static_cast<std::size_t>(n);
    }

    std::string raw;
    char buf[4096];
    for (;;) {
#if defined(_WIN32)
        const int n = ::recv(sock, buf, sizeof(buf), 0);
#else
        const ssize_t n = ::recv(sock, buf, sizeof(buf), 0);
#endif
        if (n <= 0) {
            break;
        }
        raw.append(buf, static_cast<std::size_t>(n));
        if (raw.size() > 8u * 1024u * 1024u) {
            response.errorMessage = Utf8String("Response too large");
            break;
        }
    }
#if defined(_WIN32)
    closesocket(sock);
    WSACleanup();
#else
    ::close(sock);
#endif

    if (!response.errorMessage.IsEmpty()) {
        return response;
    }

    const auto headerEnd = raw.find("\r\n\r\n");
    if (headerEnd == std::string::npos) {
        response.errorMessage = Utf8String("Malformed HTTP response");
        return response;
    }
    const std::string headers = raw.substr(0, headerEnd);
    const std::string bodyOut = raw.substr(headerEnd + 4);
    int status = 0;
    if (std::sscanf(headers.c_str(), "HTTP/%*s %d", &status) != 1) {
        response.errorMessage = Utf8String("Missing status line");
        return response;
    }
    response.statusCode = status;
    response.body = Utf8String(bodyOut.c_str());
    response.ok = status >= 200 && status < 300;
    if (!response.ok) {
        response.errorMessage = Utf8String("HTTP error status");
    }
    return response;
}

[[nodiscard]] bool AgentHttpExtractChatContent(const Utf8String& responseBody, Utf8String& contentOut) {
    std::string body(responseBody.CStr());
    // Prefer choices[0].message.content
    auto choices = body.find("\"choices\"");
    if (choices == std::string::npos) {
        return false;
    }
    auto contentKey = body.find("\"content\"", choices);
    if (contentKey == std::string::npos) {
        return false;
    }
    std::string value;
    if (!ExtractJsonStringField(body.substr(contentKey), "content", value)) {
        return false;
    }
    contentOut = Utf8String(value.c_str());
    return true;
}

}  // namespace Afire
