#pragma once

#include "afire/audio/SoundEngine.hpp"
#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/ecs/components/lighting/PointLight2DComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/scene/camera/Camera2D.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/Scene.hpp"

namespace Afire {

class IEngineContext;
class TransformComponent;

/**
 * Night Christmas scene: procedural tree, twinkling ornaments and stars, falling snow.
 * Orthographic 2D with sprite-layer VFX (Snow + tree-top sparkle).
 */
class ChristmasTree2DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    static constexpr int kSkyStarCount = 24;
    static constexpr int kOrnamentCount = 18;
    static constexpr int kSnowColumns = 18;

    Array<GameObject*> roots{};
    Camera2D camera{};
    DemoHelpHud helpHud{};
    SoundEngine* audioEngine = nullptr;

    SpriteComponent* skyStars[kSkyStarCount]{};
    float skyStarPhase[kSkyStarCount]{};
    float skyStarSpeed[kSkyStarCount]{};

    SpriteComponent* ornaments[kOrnamentCount]{};
    SpriteComponent* ornamentGlows[kOrnamentCount]{};
    TransformComponent* ornamentGlowTr[kOrnamentCount]{};
    PointLight2DComponent* ornamentLights[kOrnamentCount]{};
    Vector4 ornamentBaseTint[kOrnamentCount]{};
    float ornamentPhase[kOrnamentCount]{};
    float ornamentSpeed[kOrnamentCount]{};

    SpriteComponent* treeStarSprite = nullptr;
    SpriteComponent* treeStarGlow = nullptr;
    TransformComponent* treeStarTr = nullptr;
    PointLight2DComponent* treeStarLight = nullptr;
    float treeStarPhase = 0.0F;
    float elapsed = 0.0F;
    int animFrame = 0;
};

}  // namespace Afire
