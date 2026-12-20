#pragma once

#include "afire/agent/bake/IAssetBakePipeline.hpp"

namespace Afire {

class MeshBakePipeline final : public IAssetBakePipeline {
public:
    [[nodiscard]] AgentModality GetModality() const noexcept override { return AgentModality::Mesh; }
    [[nodiscard]] AgentBakeOutput Bake(const AgentBakeInput& input) override;
};

}  // namespace Afire
