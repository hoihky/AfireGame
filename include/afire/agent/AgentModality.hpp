#pragma once

#include <cstdint>

namespace Afire {

/** Asset generation modality for AfireAgent jobs. */
enum class AgentModality : std::uint8_t {
    Mesh = 0,
    Texture = 1,
    Material = 2,
    Vfx = 3,
    Audio = 4,
    WorldParams = 5,
    Scene = 6,
    Tilemap = 7,
    Prefab = 8,
    Sprite = 9,
    Animation = 10,
    EnvironmentVolume = 11,
};

enum class AgentJobState : std::uint8_t {
    Queued = 0,
    Running = 1,
    PreviewReady = 2,
    Accepted = 3,
    Rejected = 4,
    Failed = 5,
    Cancelled = 6,
};

enum class AgentLlmKind : std::uint8_t {
    Local = 0,
    Cloud = 1,
    Passthrough = 2,
};

}  // namespace Afire
