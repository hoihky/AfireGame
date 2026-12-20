#pragma once

#include "afire/agent/AgentModality.hpp"
#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

struct AgentBakeInput {
    AgentModality modality = AgentModality::Mesh;
    Utf8String jobId;
    Utf8String prompt;
    Utf8String llmContent;
    Utf8String outputDirectory;
};

struct AgentBakeOutput {
    bool ok = false;
    Utf8String primaryAssetPath;
    Utf8String provenancePath;
    Utf8String errorMessage;
    std::uint64_t bakeLatencyMs = 0;
};

/** Template Method: validate → bake → write provenance. */
class IAssetBakePipeline {
public:
    virtual ~IAssetBakePipeline() = default;
    [[nodiscard]] virtual AgentModality GetModality() const noexcept = 0;
    [[nodiscard]] virtual AgentBakeOutput Bake(const AgentBakeInput& input) = 0;
};

}  // namespace Afire
