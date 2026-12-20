#pragma once

#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

struct AgentLlmChatRequest {
    Utf8String systemPrompt;
    Utf8String userPrompt;
    Utf8String model;
    float temperature = 0.2f;
    int maxTokens = 2048;
};

struct AgentLlmChatResult {
    bool ok = false;
    Utf8String content;
    Utf8String errorMessage;
    std::uint64_t latencyMs = 0;
};

/**
 * Strategy interface for out-of-process LLM chat completions.
 * Implementations must not embed model weights in-process.
 */
class IAgentLlmProvider {
public:
    virtual ~IAgentLlmProvider() = default;
    [[nodiscard]] virtual AgentLlmChatResult CompleteChat(const AgentLlmChatRequest& request) = 0;
    [[nodiscard]] virtual const char* GetProviderName() const noexcept = 0;
};

}  // namespace Afire
