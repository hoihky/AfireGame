#include "afire/agent/providers/LlmProviderFactory.hpp"

#include "afire/agent/providers/HttpCloudLlmProvider.hpp"
#include "afire/agent/providers/LocalLlamaCppProvider.hpp"
#include "afire/agent/providers/PassthroughLlmProvider.hpp"
#include "afire/core/UniquePtr.hpp"

#include <cstdlib>
#include <cstring>

namespace Afire {

AgentLlmConfig LlmProviderFactory::FromEnvironment() {
    AgentLlmConfig config{};
    config.kind = AgentLlmKind::Local;
    if (const char* kind = std::getenv("AFIRE_AGENT_LLM")) {
        if (std::strcmp(kind, "cloud") == 0) {
            config.kind = AgentLlmKind::Cloud;
        } else if (std::strcmp(kind, "passthrough") == 0) {
            config.kind = AgentLlmKind::Passthrough;
        } else {
            config.kind = AgentLlmKind::Local;
        }
    }
    if (const char* local = std::getenv("AFIRE_AGENT_LOCAL_URL")) {
        config.localBaseUrl = Utf8String(local);
    }
    if (const char* endpoint = std::getenv("AFIRE_AGENT_CLOUD_ENDPOINT")) {
        config.cloudEndpoint = Utf8String(endpoint);
    }
    if (const char* key = std::getenv("AFIRE_AGENT_API_KEY")) {
        config.cloudApiKey = Utf8String(key);
    }
    if (const char* model = std::getenv("AFIRE_AGENT_CLOUD_MODEL")) {
        config.cloudModel = Utf8String(model);
    }
    if (const char* localModel = std::getenv("AFIRE_AGENT_LOCAL_MODEL")) {
        config.localModel = Utf8String(localModel);
    }
    return config;
}

UniquePtr<IAgentLlmProvider> LlmProviderFactory::Create(const AgentLlmConfig& config) {
    switch (config.kind) {
        case AgentLlmKind::Cloud: {
            auto concrete =
                    MakeUnique<HttpCloudLlmProvider>(config.cloudEndpoint, config.cloudApiKey, config.cloudModel);
            return UniquePtr<IAgentLlmProvider>(static_cast<IAgentLlmProvider*>(concrete.Release()));
        }
        case AgentLlmKind::Passthrough: {
            auto concrete = MakeUnique<PassthroughLlmProvider>();
            return UniquePtr<IAgentLlmProvider>(static_cast<IAgentLlmProvider*>(concrete.Release()));
        }
        case AgentLlmKind::Local:
        default: {
            auto concrete = MakeUnique<LocalLlamaCppProvider>(config.localBaseUrl, config.localModel);
            return UniquePtr<IAgentLlmProvider>(static_cast<IAgentLlmProvider*>(concrete.Release()));
        }
    }
}

}  // namespace Afire
