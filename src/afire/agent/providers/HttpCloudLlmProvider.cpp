#include "afire/agent/providers/HttpCloudLlmProvider.hpp"

#include "afire/agent/providers/AgentHttpClient.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

namespace Afire {
namespace {

[[nodiscard]] Utf8String EscapeJson(const Utf8String& in) {
    std::string out;
    out.reserve(in.ByteLength() + 8);
    for (std::size_t i = 0; i < in.ByteLength(); ++i) {
        const char c = in.CStr()[i];
        if (c == '\\' || c == '"') {
            out.push_back('\\');
            out.push_back(c);
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else {
            out.push_back(c);
        }
    }
    return Utf8String(out.c_str());
}

[[nodiscard]] void SplitEndpoint(const Utf8String& endpoint, Utf8String& baseOut, Utf8String& pathOut) {
    const char* e = endpoint.CStr();
    const char* scheme = std::strstr(e, "://");
    if (scheme == nullptr) {
        baseOut = endpoint;
        pathOut = Utf8String("/v1/chat/completions");
        return;
    }
    const char* hostStart = scheme + 3;
    const char* slash = std::strchr(hostStart, '/');
    if (slash == nullptr) {
        baseOut = endpoint;
        pathOut = Utf8String("/v1/chat/completions");
        return;
    }
    std::string base(e, static_cast<std::size_t>(slash - e));
    baseOut = Utf8String(base.c_str());
    pathOut = Utf8String(slash);
}

}  // namespace

HttpCloudLlmProvider::HttpCloudLlmProvider(Utf8String endpointUrl, Utf8String key, Utf8String modelName)
    : endpoint(MoveTemp(endpointUrl)), apiKey(MoveTemp(key)), model(MoveTemp(modelName)) {}

AgentLlmChatResult HttpCloudLlmProvider::CompleteChat(const AgentLlmChatRequest& request) {
    AgentLlmChatResult result{};
    if (endpoint.IsEmpty() || apiKey.IsEmpty()) {
        result.errorMessage = Utf8String("HttpCloudLlmProvider: endpoint and apiKey required");
        return result;
    }
    Utf8String base;
    Utf8String path;
    SplitEndpoint(endpoint, base, path);

    const Utf8String& useModel = request.model.IsEmpty() ? model : request.model;
    char tempBuf[64];
    std::snprintf(tempBuf, sizeof(tempBuf), "%.3f", static_cast<double>(request.temperature));
    std::string json;
    json += "{\"model\":\"";
    json += EscapeJson(useModel).CStr();
    json += "\",\"temperature\":";
    json += tempBuf;
    json += ",\"max_tokens\":";
    json += std::to_string(request.maxTokens);
    json += ",\"messages\":[{\"role\":\"system\",\"content\":\"";
    json += EscapeJson(request.systemPrompt).CStr();
    json += "\"},{\"role\":\"user\",\"content\":\"";
    json += EscapeJson(request.userPrompt).CStr();
    json += "\"}]}";

    const auto t0 = std::chrono::steady_clock::now();
    const AgentHttpResponse http =
            AgentHttpClient::PostJson(base.CStr(), path.CStr(), json.c_str(), apiKey.CStr());
    const auto t1 = std::chrono::steady_clock::now();
    result.latencyMs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
    if (!http.ok) {
        result.errorMessage = http.errorMessage.IsEmpty() ? Utf8String("HttpCloud HTTP failed") : http.errorMessage;
        return result;
    }
    if (!AgentHttpExtractChatContent(http.body, result.content)) {
        result.errorMessage = Utf8String("HttpCloud: missing chat content");
        return result;
    }
    result.ok = true;
    return result;
}

}  // namespace Afire
