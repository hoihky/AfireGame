#include "afire/agent/providers/LocalLlamaCppProvider.hpp"

#include "afire/agent/providers/AgentHttpClient.hpp"

#include <chrono>
#include <cstdio>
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

[[nodiscard]] Utf8String BuildChatJson(const AgentLlmChatRequest& request, const Utf8String& defaultModel) {
    const Utf8String& model = request.model.IsEmpty() ? defaultModel : request.model;
    char tempBuf[64];
    std::snprintf(tempBuf, sizeof(tempBuf), "%.3f", static_cast<double>(request.temperature));
    std::string json;
    json.reserve(256 + request.systemPrompt.ByteLength() + request.userPrompt.ByteLength());
    json += "{\"model\":\"";
    json += EscapeJson(model).CStr();
    json += "\",\"temperature\":";
    json += tempBuf;
    json += ",\"max_tokens\":";
    json += std::to_string(request.maxTokens);
    json += ",\"messages\":[{\"role\":\"system\",\"content\":\"";
    json += EscapeJson(request.systemPrompt).CStr();
    json += "\"},{\"role\":\"user\",\"content\":\"";
    json += EscapeJson(request.userPrompt).CStr();
    json += "\"}]}";
    return Utf8String(json.c_str());
}

}  // namespace

LocalLlamaCppProvider::LocalLlamaCppProvider(Utf8String baseUrlIn, Utf8String modelName)
    : baseUrl(MoveTemp(baseUrlIn)), model(MoveTemp(modelName)) {}

AgentLlmChatResult LocalLlamaCppProvider::CompleteChat(const AgentLlmChatRequest& request) {
    AgentLlmChatResult result{};
    const auto t0 = std::chrono::steady_clock::now();
    const Utf8String body = BuildChatJson(request, model);
    const AgentHttpResponse http = AgentHttpClient::PostJson(baseUrl.CStr(), "/v1/chat/completions", body.CStr(), nullptr);
    const auto t1 = std::chrono::steady_clock::now();
    result.latencyMs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
    if (!http.ok) {
        result.errorMessage = http.errorMessage.IsEmpty() ? Utf8String("LocalLlamaCpp HTTP failed") : http.errorMessage;
        return result;
    }
    if (!AgentHttpExtractChatContent(http.body, result.content)) {
        result.errorMessage = Utf8String("LocalLlamaCpp: missing choices[].message.content");
        return result;
    }
    result.ok = true;
    return result;
}

}  // namespace Afire
