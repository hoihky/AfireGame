#pragma once

#include "afire/audio/SoundEngine.hpp"
#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/scene/camera/FlyCamera.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/Scene.hpp"

namespace Afire {

class IEngineContext;

/** Night Christmas scene in 3D: layered tree, ornament lights, sky stars, volumetric snowfall. */
class ChristmasTree3DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    static constexpr int kStarCount = 28;
    static constexpr int kOrnamentCount = 36;
    static constexpr int kGarlandCount = 40;
    static constexpr int kBulbCount = 48;
    static constexpr int kSnowGrid = 6;

    Array<GameObject*> roots{};
    FlyCamera camera{};
    DemoHelpHud helpHud{};
    SoundEngine* audioEngine = nullptr;
    Vector3 lookTarget{0.0F, 4.5F, 0.0F};
    float cameraPathTime = 0.0F;
    bool cinematicCamera = true;

    SharedPtr<Mesh> skyMesh{};
    SharedPtr<Mesh> groundMesh{};
    SharedPtr<Mesh> trunkMesh{};
    SharedPtr<Mesh> coneMesh{};
    SharedPtr<Mesh> sphereMesh{};
    SharedPtr<Mesh> starMesh{};
    SharedPtr<Mesh> giftMesh{};
    SharedPtr<Mesh> caneMesh{};
    SharedPtr<Texture2D> foliageTex{};
    SharedPtr<Texture2D> barkTex{};
    SharedPtr<Texture2D> snowGroundTex{};
    SharedPtr<Texture2D> snowflakeTex{};

    MeshComponent* starMeshes[kStarCount]{};
    MaterialComponent* starMats[kStarCount]{};
    float starPhase[kStarCount]{};
    float starSpeed[kStarCount]{};

    MaterialComponent* ornamentMats[kOrnamentCount]{};
    float ornamentPhase[kOrnamentCount]{};
    float ornamentSpeed[kOrnamentCount]{};

    MaterialComponent* garlandMats[kGarlandCount]{};
    float garlandPhase[kGarlandCount]{};

    MaterialComponent* bulbMats[kBulbCount]{};
    MaterialComponent* bulbHaloMats[kBulbCount]{};
    TransformComponent* bulbHaloTr[kBulbCount]{};
    PointLightComponent* bulbLights[kBulbCount]{};
    float bulbPhase[kBulbCount]{};
    float bulbSpeed[kBulbCount]{};
    float bulbScale[kBulbCount]{};
    Vector3 bulbColor[kBulbCount]{};

    MaterialComponent* treeStarMat = nullptr;
    MaterialComponent* treeStarBulbMat = nullptr;
    TransformComponent* treeStarTr = nullptr;
    PointLightComponent* treeStarLight = nullptr;
    float elapsed = 0.0F;
    int animFrame = 0;
};

}  // namespace Afire
