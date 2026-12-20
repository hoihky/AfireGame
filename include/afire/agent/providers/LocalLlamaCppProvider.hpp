#pragma once

#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

/** Default LLM provider: llama.cpp OpenAI-compatible server (default http://localhost:9931). */
class LocalLlamaCppProvider final : public IAgentLlmProvider {
public:
    explicit LocalLlamaCppProvider(Utf8String baseUrl = Utf8String("http://localhost:9931"),
                                   Utf8String modelName = Utf8String("local"));

    [[nodiscard]] AgentLlmChatResult CompleteChat(const AgentLlmChatRequest& request) override;
    [[nodiscard]] const char* GetProviderName() const noexcept override { return "LocalLlamaCpp"; }

private:
    Utf8String baseUrl;
    Utf8String model;
};

}  // namespace Afire
