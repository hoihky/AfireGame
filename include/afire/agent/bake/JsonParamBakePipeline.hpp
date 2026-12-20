#pragma once

#include "afire/agent/bake/IAssetBakePipeline.hpp"

namespace Afire {

/**
 * Deterministic bake for schema-validated JSON modalities (texture/material/vfx/audio/world/scene/...).
 * Writes llm JSON (or a minimal default) to assets/generated plus provenance.
 */
class JsonParamBakePipeline final : public IAssetBakePipeline {
public:
    explicit JsonParamBakePipeline(AgentModality modalityIn, const char* fileExtension);

    [[nodiscard]] AgentModality GetModality() const noexcept override { return modality; }
    [[nodiscard]] AgentBakeOutput Bake(const AgentBakeInput& input) override;

private:
    AgentModality modality;
    Utf8String extension;
};

}  // namespace Afire
