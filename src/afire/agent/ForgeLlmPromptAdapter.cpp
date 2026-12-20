#include "afire/agent/ForgeLlmPromptAdapter.hpp"

namespace Afire {

ForgeLlmPromptAdapter::ForgeLlmPromptAdapter(UniquePtr<IAgentLlmProvider> provider) : llm(MoveTemp(provider)) {}

ForgePromptResult ForgeLlmPromptAdapter::Request(const ForgePrompt& prompt) {
    ForgePromptResult result{};
    if (!llm) {
        result.diagnostics.Add(ForgeDiagCode::ProviderError, 1, 1, "ForgeLlmPromptAdapter: null LLM");
        return result;
    }
    AgentLlmChatRequest req{};
    req.systemPrompt = Utf8String(
            "You generate ForgeLang only for AfireForge. End with export(...) or export_skinned(...). "
            "No markdown fences.");
    req.userPrompt = prompt.text;
    if (!prompt.styleHints.IsEmpty()) {
        req.userPrompt.AppendUtf8("\nStyle: ");
        req.userPrompt.AppendUtf8(prompt.styleHints.CStr());
    }
    const AgentLlmChatResult chat = llm->CompleteChat(req);
    if (!chat.ok) {
        result.diagnostics.Add(ForgeDiagCode::ProviderError, 1, 1, chat.errorMessage.CStr());
        return result;
    }
    result.ok = true;
    result.forgeScript = chat.content;
    return result;
}

}  // namespace Afire
