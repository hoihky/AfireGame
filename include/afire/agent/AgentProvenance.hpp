#pragma once

#include "afire/agent/AgentJob.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

[[nodiscard]] bool AgentWriteProvenanceFile(
        const char* path,
        const AgentJob& job,
        const char* providerName,
        const char* primaryAssetPath);

[[nodiscard]] bool AgentEnsureDirectory(const char* path);

}  // namespace Afire
