#pragma once

#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

/** Cloud chat-completions provider (OpenAI-compatible HTTP). */
class HttpCloudLlmProvider final : public IAgentLlmProvider {
public:
    HttpCloudLlmProvider(Utf8String endpointUrl, Utf8String apiKey, Utf8String modelName);

    [[nodiscard]] AgentLlmChatResult CompleteChat(const AgentLlmChatRequest& request) override;
    [[nodiscard]] const char* GetProviderName() const noexcept override { return "HttpCloud"; }

private:
    Utf8String endpoint;
    Utf8String apiKey;
    Utf8String model;
};

}  // namespace Afire
