#pragma once

#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/forge/providers/IForgePromptProvider.hpp"

namespace Afire {

/** Adapts IAgentLlmProvider → IForgePromptProvider (Adapter pattern). */
class ForgeLlmPromptAdapter final : public IForgePromptProvider {
public:
    explicit ForgeLlmPromptAdapter(UniquePtr<IAgentLlmProvider> provider);

    [[nodiscard]] ForgePromptResult Request(const ForgePrompt& prompt) override;

private:
    UniquePtr<IAgentLlmProvider> llm;
};

}  // namespace Afire
