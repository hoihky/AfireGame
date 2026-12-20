#pragma once

#include "afire/agent/AgentModality.hpp"
#include "afire/agent/bake/IAssetBakePipeline.hpp"
#include "afire/core/Utf8String.hpp"

namespace Afire {

struct AgentJobTiming {
    std::uint64_t llmMs = 0;
    std::uint64_t validateMs = 0;
    std::uint64_t bakeMs = 0;
    std::uint64_t totalMs = 0;
};

struct AgentJob {
    Utf8String id;
    AgentModality modality = AgentModality::Mesh;
    AgentJobState state = AgentJobState::Queued;
    Utf8String prompt;
    Utf8String llmRaw;
    Utf8String errorMessage;
    Utf8String previewAssetPath;
    Utf8String provenancePath;
    AgentJobTiming timing{};
    bool cancelRequested = false;
};

struct AgentJobSubmitRequest {
    AgentModality modality = AgentModality::Mesh;
    Utf8String prompt;
    Utf8String outputRoot;
};

}  // namespace Afire
