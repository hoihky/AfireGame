#include "afire/forge/providers/LocalLlmForgeProvider.hpp"

#include "afire/agent/ForgeLlmPromptAdapter.hpp"
#include "afire/agent/providers/LlmProviderFactory.hpp"
#include "afire/agent/providers/LocalLlamaCppProvider.hpp"

namespace Afire {

ForgePromptResult LocalLlmForgeProvider::Request(const ForgePrompt& prompt) {
    AgentLlmConfig config = LlmProviderFactory::FromEnvironment();
    config.kind = AgentLlmKind::Local;
    ForgeLlmPromptAdapter adapter(LlmProviderFactory::Create(config));
    return adapter.Request(prompt);
}

}  // namespace Afire
