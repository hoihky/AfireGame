#pragma once

#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

/**
 * CI/offline provider: returns a fixed ForgeLang (or JSON) fixture without network I/O.
 * When userPrompt starts with "JSON:", returns a minimal modality JSON body instead.
 */
class PassthroughLlmProvider final : public IAgentLlmProvider {
public:
    [[nodiscard]] AgentLlmChatResult CompleteChat(const AgentLlmChatRequest& request) override;
    [[nodiscard]] const char* GetProviderName() const noexcept override { return "Passthrough"; }

    void SetForgeFixture(Utf8String script) noexcept { forgeFixture = MoveTemp(script); }

private:
    Utf8String forgeFixture;
};

}  // namespace Afire
