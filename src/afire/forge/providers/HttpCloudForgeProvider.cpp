#include "afire/forge/providers/HttpCloudForgeProvider.hpp"

#include "afire/agent/ForgeLlmPromptAdapter.hpp"
#include "afire/agent/providers/HttpCloudLlmProvider.hpp"
#include "afire/core/UniquePtr.hpp"

namespace Afire {
namespace {

[[nodiscard]] Utf8String MakeOfflineSkinnedTemplate(const ForgePrompt& prompt) {
    // Deterministic offline fallback when no cloud endpoint is configured.
    // Produces a skinned capsule humanoid so 2B contract is exercisable without network.
    (void)prompt;
    return Utf8String(
            "torso = capsule(0.18, 0.7) | coat(\"skin\", color=(0.90, 0.74, 0.62), rough=0.55)\n"
            "head = capsule(0.12, 0.28) | move(0, 0.55, 0)\n"
            "body = torso | fuse(head)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, method=\"distance\", radius=0.35)\n"
            "idle = clip(\"Idle\", 30, {0: pose(arm, {}), 15: pose(arm, {Spine: (0, 8, 0)}), 30: "
            "pose(arm, {})})\n"
            "export_skinned(skinned, arm, clips=[idle], \"forge/cloud_fallback\")\n");
}

}  // namespace

ForgePromptResult HttpCloudForgeProvider::Request(const ForgePrompt& prompt) {
    if (endpointUrl.IsEmpty() || apiKey.IsEmpty()) {
        ForgePromptResult result{};
        result.ok = true;
        result.forgeScript = MakeOfflineSkinnedTemplate(prompt);
        return result;
    }
    auto concrete = MakeUnique<HttpCloudLlmProvider>(endpointUrl, apiKey, model);
    UniquePtr<IAgentLlmProvider> cloud(static_cast<IAgentLlmProvider*>(concrete.Release()));
    ForgeLlmPromptAdapter adapter(MoveTemp(cloud));
    return adapter.Request(prompt);
}

}  // namespace Afire
