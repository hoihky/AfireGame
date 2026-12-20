#pragma once

#include "afire/agent/AgentModality.hpp"
#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

struct AgentLlmConfig {
    AgentLlmKind kind = AgentLlmKind::Local;
    Utf8String localBaseUrl{Utf8String("http://localhost:9931")};
    Utf8String cloudEndpoint;
    Utf8String cloudApiKey;
    Utf8String cloudModel{Utf8String("gpt-4o-mini")};
    Utf8String localModel{Utf8String("local")};
};

/** Factory: builds Strategy providers. Default kind is Local (llama.cpp). */
class LlmProviderFactory {
public:
    /** Reads AFIRE_AGENT_LLM (local|cloud|passthrough), URLs, and keys from the environment. */
    [[nodiscard]] static AgentLlmConfig FromEnvironment();

    [[nodiscard]] static UniquePtr<IAgentLlmProvider> Create(const AgentLlmConfig& config);
};

}  // namespace Afire
