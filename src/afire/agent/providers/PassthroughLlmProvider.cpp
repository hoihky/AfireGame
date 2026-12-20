#include "afire/agent/providers/PassthroughLlmProvider.hpp"

#include <cstring>

namespace Afire {

AgentLlmChatResult PassthroughLlmProvider::CompleteChat(const AgentLlmChatRequest& request) {
    AgentLlmChatResult result{};
    result.ok = true;
    result.latencyMs = 0;
    if (!request.userPrompt.IsEmpty() && std::strncmp(request.userPrompt.CStr(), "JSON:", 5) == 0) {
        result.content = Utf8String(
                "{\"width\":64,\"height\":64,\"kind\":\"checker\",\"colorA\":[0.2,0.2,0.2],\"colorB\":[0.8,0.8,0.8]}");
        return result;
    }
    if (!forgeFixture.IsEmpty()) {
        result.content = forgeFixture;
        return result;
    }
    result.content = Utf8String(
            "crate = box(1, 1, 1) | coat(\"wood\", color=(0.55, 0.35, 0.18), rough=0.7)\n"
            "export(crate, \"generated/passthrough_crate\")\n");
    return result;
}

}  // namespace Afire
