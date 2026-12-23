#include "afire/demo/ChristmasTree3DDemo.hpp"

#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/render/scene/SceneShadingModel.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/math/Constants.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/vfx/VfxLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>

namespace Afire {

namespace {

GameObject& AddRoot(GameWorld& world, Array<GameObject*>& roots, const char* name) {
    GameObject* go = world.Entities().Create();
    go->GetName() = Utf8String(name);
    roots.PushBack(go);
    return *go;
}

/** Cone along +Y, base on XZ at y=-halfH, tip at y=+halfH. */
Mesh MakeConeMesh(const float radius, const float height, const int segments) {
    Mesh m{Utf8String("ChristmasTree3D/Cone")};
    const int segs = std::max(3, segments);
    const float halfH = height * 0.5F;
    const float r = std::max(1.0e-4F, radius);

    Mesh::Vertex tip{};
    tip.position = {0.0F, halfH, 0.0F};
    tip.normal = {0.0F, 1.0F, 0.0F};
    tip.texCoord = {0.5F, 1.0F};
    m.AddVertex(tip);

    for (int i = 0; i <= segs; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segs);
        const float ang = t * TwoPi;
        const float x = r * std::cos(ang);
        const float z = r * std::sin(ang);
        Mesh::Vertex v{};
        v.position = {x, -halfH, z};
        Vector3 n{x, r * 0.55F, z};
        if (n.LengthSquared() > 1.0e-8F) {
            n = n.Normalized();
        } else {
            n = {0.0F, 1.0F, 0.0F};
        }
        v.normal = n;
        v.texCoord = {t, 0.0F};
        m.AddVertex(v);
    }

    for (int i = 0; i < segs; ++i) {
        m.AddTriangle(0U, static_cast<std::uint32_t>(1 + i), static_cast<std::uint32_t>(2 + i));
    }

    const std::uint32_t baseCenter = static_cast<std::uint32_t>(m.GetVertices().GetSize());
    Mesh::Vertex bc{};
    bc.position = {0.0F, -halfH, 0.0F};
    bc.normal = {0.0F, -1.0F, 0.0F};
    bc.texCoord = {0.5F, 0.5F};
    m.AddVertex(bc);
    for (int i = 0; i < segs; ++i) {
        m.AddTriangle(
                baseCenter, static_cast<std::uint32_t>(2 + i), static_cast<std::uint32_t>(1 + i));
    }

    MeshSubmesh sub{};
    sub.indexOffset = 0;
    sub.indexCount = static_cast<std::uint32_t>(m.GetIndices().GetSize());
    m.GetSubmeshes().PushBack(sub);
    return m;
}

void AddStarVertex(Mesh& mesh, const Vector3& p, const Vector3& n) {
    Mesh::Vertex v{};
    v.position = p;
    v.normal = n;
    v.texCoord = {p.x * 0.5F + 0.5F, p.y * 0.5F + 0.5F};
    mesh.AddVertex(v);
}

Mesh MakeStarMesh() {
    Mesh m{Utf8String("ChristmasTree3D/Star")};
    constexpr float outerR = 1.0F;
    constexpr float innerR = 0.40F;
    Vector3 rim[10]{};
    for (int i = 0; i < 10; ++i) {
        // Tip points +Y so the star sits upright when billboarded.
        const float ang = HalfPi + static_cast<float>(i) * (Pi / 5.0F);
        const float r = (i % 2 == 0) ? outerR : innerR;
        rim[i] = {std::cos(ang) * r, std::sin(ang) * r, 0.0F};
    }

    AddStarVertex(m, Vector3::Zero, Vector3::UnitZ);
    for (int i = 0; i < 10; ++i) {
        AddStarVertex(m, rim[i], Vector3::UnitZ);
    }
    for (int i = 0; i < 10; ++i) {
        m.AddTriangle(0U, static_cast<std::uint32_t>(1 + i), static_cast<std::uint32_t>(1 + ((i + 1) % 10)));
    }

    MeshSubmesh sub{};
    sub.indexOffset = 0;
    sub.indexCount = static_cast<std::uint32_t>(m.GetIndices().GetSize());
    m.GetSubmeshes().PushBack(sub);
    return m;
}

Quaternion BillboardFacingCamera(const Vector3& starPos, const Vector3& cameraPos) {
    Vector3 forward = cameraPos - starPos;
    if (forward.LengthSquared() < 1.0e-8F) {
        return Quaternion::Identity;
    }
    forward = forward.Normalized();
    Vector3 right = Vector3::Cross(Vector3::UnitY, forward);
    if (right.LengthSquared() < 1.0e-8F) {
        right = Vector3::UnitX;
    } else {
        right = right.Normalized();
    }
    const Vector3 up = Vector3::Cross(forward, right).Normalized();

    const float m00 = right.x;
    const float m10 = right.y;
    const float m20 = right.z;
    const float m01 = up.x;
    const float m11 = up.y;
    const float m21 = up.z;
    const float m02 = forward.x;
    const float m12 = forward.y;
    const float m22 = forward.z;
    const float trace = m00 + m11 + m22;
    Quaternion q{};
    if (trace > 0.0F) {
        const float s = std::sqrt(trace + 1.0F) * 2.0F;
        q.w = 0.25F * s;
        q.x = (m21 - m12) / s;
        q.y = (m02 - m20) / s;
        q.z = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        const float s = std::sqrt(1.0F + m00 - m11 - m22) * 2.0F;
        q.w = (m21 - m12) / s;
        q.x = 0.25F * s;
        q.y = (m01 + m10) / s;
        q.z = (m02 + m20) / s;
    } else if (m11 > m22) {
        const float s = std::sqrt(1.0F + m11 - m00 - m22) * 2.0F;
        q.w = (m02 - m20) / s;
        q.x = (m01 + m10) / s;
        q.y = 0.25F * s;
        q.z = (m12 + m21) / s;
    } else {
        const float s = std::sqrt(1.0F + m22 - m00 - m11) * 2.0F;
        q.w = (m10 - m01) / s;
        q.x = (m02 + m20) / s;
        q.y = (m12 + m21) / s;
        q.z = 0.25F * s;
    }
    return q.Normalized();
}

void ConfigureSkySnow(
        ParticleEmitterComponent& pe,
        const SharedPtr<Texture2D>& flake,
        const float rate,
        const float speedMin,
        const float speedMax,
        const Vector3& gravity) {
    VfxLibrary::ApplyBuiltin(VfxBuiltinId::Snow, pe);
    pe.SetTexture(flake);
    pe.SetRenderSpace(ParticleRenderSpace::CameraBillboard);
    pe.SetEmissionModuleId("continuous");
    pe.SetUseLocalEmission(true);
    pe.SetEmissionDirection(Vector3{gravity.x * 0.35F, -1.0F, gravity.z * 0.35F}.Normalized());
    pe.SetSpreadAngleRadians(0.42F);
    pe.SetMaxParticles(220);
    pe.SetEmissionRate(rate);
    pe.SetSpeedRange(speedMin, speedMax);
    pe.SetLifetime(10.5F, 12.5F);
    pe.SetStartEndSize(0.20F, 0.15F);
    pe.SetGravity(gravity);
    pe.SetStartEndColor(Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Vector4{0.94F, 0.97F, 1.0F, 0.18F});
}

[[nodiscard]] float Rand01(std::uint32_t& rng) noexcept {
    rng = rng * 1664525U + 1013904223U;
    return static_cast<float>((rng >> 8) % 1000U) / 1000.0F;
}

[[nodiscard]] float Hash21(const float x, const float y) noexcept {
    const float n = std::sin(x * 127.1F + y * 311.7F) * 43758.5453F;
    return n - std::floor(n);
}

SharedPtr<Texture2D> MakePineNeedleTexture() {
    constexpr std::uint32_t s = 256;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    for (std::uint32_t y = 0; y < s; ++y) {
        for (std::uint32_t x = 0; x < s; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(s);
            const float v = static_cast<float>(y) / static_cast<float>(s);
            const float n0 = Hash21(u * 18.0F, v * 18.0F);
            const float n1 = Hash21(u * 42.0F + 3.1F, v * 9.0F);
            // Needle streaks: thin bright/dark bands along V with slight U wobble.
            const float wobble = 0.035F * std::sin(v * 38.0F + n0 * 6.0F);
            const float needle = std::fabs(std::sin((u + wobble) * 90.0F + v * 12.0F));
            const float twig = std::pow(std::fabs(std::sin(v * 14.0F + n1 * 2.0F)), 8.0F);
            float r = 0.06F + 0.05F * n0;
            float g = 0.18F + 0.22F * needle + 0.08F * n1;
            float b = 0.05F + 0.04F * n0;
            // Darker inner shadow and lighter needle tips
            g *= 0.72F + 0.38F * needle;
            r += 0.04F * twig;
            g -= 0.05F * twig;
            // Occasional dry needle flecks
            if (n0 > 0.92F) {
                r = 0.28F;
                g = 0.22F;
                b = 0.08F;
            }
            const std::size_t i = (static_cast<std::size_t>(y) * s + x) * 4U;
            px[i + 0U] = static_cast<std::uint8_t>(std::clamp(r, 0.0F, 1.0F) * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(std::clamp(g, 0.0F, 1.0F) * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(std::clamp(b, 0.0F, 1.0F) * 255.0F);
            px[i + 3U] = 255;
        }
    }
    Texture2D tex{Utf8String("ChristmasTree3D/PineNeedles")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

SharedPtr<Texture2D> MakeBarkTexture() {
    constexpr std::uint32_t s = 128;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    for (std::uint32_t y = 0; y < s; ++y) {
        for (std::uint32_t x = 0; x < s; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(s);
            const float v = static_cast<float>(y) / static_cast<float>(s);
            const float grain = 0.5F + 0.5F * std::sin(u * 48.0F + Hash21(u * 8.0F, v * 3.0F) * 4.0F);
            const float crack = std::pow(std::fabs(std::sin(u * 22.0F + v * 2.0F)), 10.0F);
            const float n = Hash21(u * 30.0F, v * 30.0F);
            float r = 0.28F + 0.12F * grain + 0.06F * n;
            float g = 0.16F + 0.07F * grain + 0.03F * n;
            float b = 0.08F + 0.03F * grain;
            r *= 1.0F - 0.35F * crack;
            g *= 1.0F - 0.35F * crack;
            b *= 1.0F - 0.35F * crack;
            const std::size_t i = (static_cast<std::size_t>(y) * s + x) * 4U;
            px[i + 0U] = static_cast<std::uint8_t>(std::clamp(r, 0.0F, 1.0F) * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(std::clamp(g, 0.0F, 1.0F) * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(std::clamp(b, 0.0F, 1.0F) * 255.0F);
            px[i + 3U] = 255;
        }
    }
    Texture2D tex{Utf8String("ChristmasTree3D/Bark")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

SharedPtr<Texture2D> MakeSnowGroundTexture() {
    constexpr std::uint32_t s = 256;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    for (std::uint32_t y = 0; y < s; ++y) {
        for (std::uint32_t x = 0; x < s; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(s);
            const float v = static_cast<float>(y) / static_cast<float>(s);
            const float n = Hash21(u * 24.0F, v * 24.0F);
            const float sparkle = Hash21(u * 90.0F, v * 90.0F);
            float shade = 0.82F + 0.12F * n;
            if (sparkle > 0.97F) {
                shade = 1.0F;
            }
            const float r = 0.86F * shade;
            const float g = 0.90F * shade;
            const float b = 0.98F * shade;
            const std::size_t i = (static_cast<std::size_t>(y) * s + x) * 4U;
            px[i + 0U] = static_cast<std::uint8_t>(std::clamp(r, 0.0F, 1.0F) * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(std::clamp(g, 0.0F, 1.0F) * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(std::clamp(b, 0.0F, 1.0F) * 255.0F);
            px[i + 3U] = 255;
        }
    }
    Texture2D tex{Utf8String("ChristmasTree3D/SnowGround")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

void PrewarmEmitter3D(ParticleEmitterComponent& pe, GameObject& owner, IEngineContext& context, const float seconds) {
    FrameTiming step{};
    step.deltaTimeSeconds = 1.0F / 30.0F;
    const int steps = std::max(1, static_cast<int>(seconds * 30.0F));
    for (int i = 0; i < steps; ++i) {
        pe.OnUpdate(step, owner, context);
    }
}

SharedPtr<Texture2D> MakeSnowflakeTexture() {
    constexpr std::uint32_t s = 32;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    const float cx = 16.0F;
    const float cy = 16.0F;
    for (std::uint32_t y = 0; y < s; ++y) {
        for (std::uint32_t x = 0; x < s; ++x) {
            const float dx = static_cast<float>(x) + 0.5F - cx;
            const float dy = static_cast<float>(y) + 0.5F - cy;
            const float d = std::sqrt(dx * dx + dy * dy);
            float a = 0.0F;
            if (d < 6.4F) {
                a = 1.0F;
            } else if (d < 11.5F) {
                a = 1.0F - (d - 6.4F) / 5.1F;
            }
            const std::size_t i = (static_cast<std::size_t>(y) * s + x) * 4U;
            px[i + 0U] = 250;
            px[i + 1U] = 252;
            px[i + 2U] = 255;
            px[i + 3U] = static_cast<std::uint8_t>(std::clamp(a, 0.0F, 1.0F) * 255.0F);
        }
    }
    for (int arm = 0; arm < 6; ++arm) {
        const float ang = static_cast<float>(arm) * TwoPi / 6.0F;
        for (int d = 2; d <= 12; ++d) {
            const float t = 1.0F - static_cast<float>(d) / 12.0F;
            const int x = static_cast<int>(cx + std::cos(ang) * static_cast<float>(d));
            const int y = static_cast<int>(cy + std::sin(ang) * static_cast<float>(d));
            if (x < 0 || y < 0 || x >= static_cast<int>(s) || y >= static_cast<int>(s)) {
                continue;
            }
            const std::size_t i = (static_cast<std::size_t>(y) * s + static_cast<std::size_t>(x)) * 4U;
            const float a = 0.92F * t;
            px[i + 3U] = static_cast<std::uint8_t>(
                    std::max(static_cast<float>(px[i + 3U]), a * 255.0F));
        }
    }
    Texture2D tex{Utf8String("ChristmasTree3D/Snowflake")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

}  // namespace

void ChristmasTree3DDemo::Load(GameWorld& world, IEngineContext& context) {
    Unload(world);
    elapsed = 0.0F;
    animFrame = 0;

    skyMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Sky"));
    *skyMesh = Mesh::CreateSkySphere(1.0F, 20, 40);
    groundMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Ground"));
    *groundMesh = Mesh::CreateGroundPlane(kSceneGroundHalfExtent);
    trunkMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Trunk"));
    *trunkMesh = Mesh::CreateCylinder(0.28F, 1.0F, 14, true);
    coneMesh = MakeShared<Mesh>(MakeConeMesh(1.0F, 1.0F, 48));
    sphereMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Sphere"));
    *sphereMesh = Mesh::CreateSkySphere(0.12F, 6, 10);
    starMesh = MakeShared<Mesh>(MakeStarMesh());
    giftMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Gift"));
    *giftMesh = Mesh::CreateUnitCube();
    caneMesh = MakeShared<Mesh>(Utf8String("ChristmasTree3D/Cane"));
    *caneMesh = Mesh::CreateCylinder(0.05F, 1.0F, 10, true);

    foliageTex = MakePineNeedleTexture();
    barkTex = MakeBarkTexture();
    snowGroundTex = MakeSnowGroundTexture();
    snowflakeTex = MakeSnowflakeTexture();
    world.Assets().RegisterTexture(foliageTex, "afire/christmas_tree_3d/pine");
    world.Assets().RegisterTexture(barkTex, "afire/christmas_tree_3d/bark");
    world.Assets().RegisterTexture(snowGroundTex, "afire/christmas_tree_3d/snow_ground");
    world.Assets().RegisterTexture(snowflakeTex, "afire/christmas_tree_3d/snowflake");

    GameObject& sky = AddRoot(world, roots, "NightSky");
    TransformComponent& skyTr = *sky.AddComponent<TransformComponent>();
    skyTr.SetUniformScale(120.0F);
    SkyComponent* skyComp = sky.AddComponent<SkyComponent>(SceneSkyMode::Box);
    // Near-black with a hint of deep navy so the night reads clearly against white snow.
    skyComp->SetTint({0.0F, 0.0F, 0.02F});
    sky.AddComponent<MeshComponent>(skyMesh, SceneMeshSlot::Custom, Vector3{0.0F, 0.0F, 0.015F});

    GameObject& ground = AddRoot(world, roots, "SnowGround");
    ground.AddComponent<TransformComponent>();
    ground.AddComponent<MeshComponent>(
            groundMesh, SceneMeshSlot::GroundPlane, Vector3{0.92F, 0.95F, 1.0F});
    MaterialComponent* groundMat = ground.AddComponent<MaterialComponent>();
    groundMat->SetBaseColorTexture(snowGroundTex);
    groundMat->SetTint({0.95F, 0.97F, 1.0F});
    groundMat->SetRoughness(0.78F);
    groundMat->SetMetallic(0.0F);

    // Dim cool moonlight
    GameObject& moon = AddRoot(world, roots, "MoonLight");
    TransformComponent& moonTr = *moon.AddComponent<TransformComponent>();
    moonTr.SetTranslation({22.0F, 32.0F, -14.0F});
    PointLightComponent* moonPl = moon.AddComponent<PointLightComponent>();
    moonPl->SetColor({0.35F, 0.45F, 0.75F});
    moonPl->SetIntensity(0.7F);
    moonPl->SetRange(95.0F);
    moonPl->SetCastsShadow(false);

    // Colored accent lights around the tree for festive lighting
    const Vector3 accentColors[] = {
            {1.0F, 0.18F, 0.12F},
            {0.2F, 0.85F, 1.0F},
            {1.0F, 0.82F, 0.15F},
            {0.75F, 0.25F, 1.0F},
            {0.2F, 1.0F, 0.4F},
            {1.0F, 0.45F, 0.15F},
            {0.4F, 0.55F, 1.0F},
            {1.0F, 0.25F, 0.55F},
    };
    for (int i = 0; i < 8; ++i) {
        const float ang = static_cast<float>(i) / 8.0F * TwoPi;
        const float rad = 5.2F;
        char name[32];
        std::snprintf(name, sizeof(name), "AccentLight_%d", i);
        GameObject& light = AddRoot(world, roots, name);
        TransformComponent& tr = *light.AddComponent<TransformComponent>();
        tr.SetTranslation({std::cos(ang) * rad, 2.4F + 0.6F * static_cast<float>(i % 3), std::sin(ang) * rad});
        PointLightComponent* pl = light.AddComponent<PointLightComponent>();
        pl->SetColor(accentColors[i]);
        pl->SetIntensity(3.8F);
        pl->SetRange(9.0F);
        pl->SetCastsShadow(false);

        // Visible glowing bulb
        tr.SetUniformScale(0.72F);
        light.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, accentColors[i]);
        MaterialComponent* mat = light.AddComponent<MaterialComponent>();
        mat->SetTint(accentColors[i]);
        mat->SetEmissive(accentColors[i], 7.0F);
        mat->SetMetallic(0.3F);
        mat->SetRoughness(0.35F);
    }

    constexpr float kTreeScale = 2.65F;
    lookTarget = {0.0F, 5.2F, 0.0F};

    // Tree trunk
    GameObject& trunk = AddRoot(world, roots, "TreeTrunk");
    TransformComponent& trunkTr = *trunk.AddComponent<TransformComponent>();
    trunkTr.SetTranslation({0.0F, 1.15F, 0.0F});
    trunkTr.SetScale({1.55F * kTreeScale * 0.55F, 2.1F * kTreeScale * 0.55F, 1.55F * kTreeScale * 0.55F});
    trunk.AddComponent<MeshComponent>(trunkMesh, SceneMeshSlot::Custom, Vector3{0.42F, 0.26F, 0.12F});
    MaterialComponent* trunkMat = trunk.AddComponent<MaterialComponent>();
    trunkMat->SetBaseColorTexture(barkTex);
    trunkMat->SetTint({0.85F, 0.7F, 0.5F});
    trunkMat->SetRoughness(0.92F);
    trunkMat->SetMetallic(0.0F);

    // Layered foliage cones (tip up) — larger, denser tree
    struct Tier {
        float y;
        float radius;
        float height;
        Vector3 color;
    };
    const Tier tiers[] = {
            {10.2F, 1.55F, 2.45F, {0.14F, 0.46F, 0.22F}},
            {8.35F, 2.35F, 2.75F, {0.12F, 0.42F, 0.20F}},
            {6.2F, 3.25F, 3.05F, {0.10F, 0.38F, 0.18F}},
            {3.85F, 4.2F, 3.25F, {0.09F, 0.34F, 0.16F}},
            {1.35F, 5.15F, 3.4F, {0.08F, 0.30F, 0.14F}},
    };
    for (int i = 0; i < 5; ++i) {
        char name[32];
        std::snprintf(name, sizeof(name), "TreeTier_%d", i);
        GameObject& tier = AddRoot(world, roots, name);
        TransformComponent& tr = *tier.AddComponent<TransformComponent>();
        tr.SetTranslation({0.0F, tiers[i].y, 0.0F});
        tr.SetScale({tiers[i].radius, tiers[i].height, tiers[i].radius});
        tier.AddComponent<MeshComponent>(coneMesh, SceneMeshSlot::Custom, Vector3{0.55F, 0.85F, 0.5F});
        MaterialComponent* mat = tier.AddComponent<MaterialComponent>();
        mat->SetBaseColorTexture(foliageTex);
        mat->SetTint({0.72F + 0.04F * static_cast<float>(i), 0.95F, 0.62F});
        mat->SetRoughness(0.88F);
        mat->SetMetallic(0.0F);
        mat->SetDoubleSided(true);
    }

    constexpr float kStarY = 11.85F;

    // Tree-top star with a yellow bulb and blinking yellow light.
    const Vector3 starYellow{1.0F, 0.86F, 0.18F};
    GameObject& treeStar = AddRoot(world, roots, "TreeTopStar");
    treeStarTr = treeStar.AddComponent<TransformComponent>();
    treeStarTr->SetTranslation({0.0F, kStarY, 0.0F});
    treeStarTr->SetUniformScale(1.10F);
    treeStar.AddComponent<MeshComponent>(starMesh, SceneMeshSlot::Custom, starYellow);
    treeStarMat = treeStar.AddComponent<MaterialComponent>();
    treeStarMat->SetTint(starYellow);
    treeStarMat->SetMetallic(0.15F);
    treeStarMat->SetRoughness(0.28F);
    treeStarMat->SetEmissive(starYellow, 2.6F);
    treeStarMat->SetShadingModel(SceneShadingModel::Unlit);
    treeStarMat->SetDoubleSided(true);

    GameObject& starBulb = AddRoot(world, roots, "TreeTopStarBulb");
    TransformComponent& starBulbTr = *starBulb.AddComponent<TransformComponent>();
    starBulbTr.SetTranslation({0.0F, kStarY, 0.0F});
    starBulbTr.SetUniformScale(0.70F);
    starBulb.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, starYellow);
    treeStarBulbMat = starBulb.AddComponent<MaterialComponent>();
    treeStarBulbMat->SetTint(starYellow);
    treeStarBulbMat->SetEmissive(starYellow, 2.8F);
    treeStarBulbMat->SetMetallic(0.0F);
    treeStarBulbMat->SetRoughness(0.32F);
    treeStarBulbMat->SetShadingModel(SceneShadingModel::Unlit);
    treeStarLight = starBulb.AddComponent<PointLightComponent>();
    treeStarLight->SetColor(starYellow);
    treeStarLight->SetIntensity(8.5F);
    treeStarLight->SetRange(18.0F);
    treeStarLight->SetCastsShadow(false);

    const Vector3 palette[] = {
            {1.0F, 0.2F, 0.16F},
            {1.0F, 0.82F, 0.18F},
            {0.35F, 0.75F, 1.0F},
            {0.95F, 0.95F, 1.0F},
            {0.85F, 0.35F, 0.95F},
            {0.25F, 0.95F, 0.45F},
    };
    std::uint32_t rng = 0xC0FFEE42u;

    // Ornaments with warm point lights
    for (int i = 0; i < kOrnamentCount; ++i) {
        rng = rng * 1664525U + 1013904223U;
        const float ang = static_cast<float>(i) / static_cast<float>(kOrnamentCount) * TwoPi +
                          0.35F * static_cast<float>(i % 5);
        const float band = static_cast<float>(i % 5);
        const float height = 2.0F + band * 1.55F + 0.25F * (static_cast<float>((rng >> 8) % 100U) / 100.0F);
        const float rad = 1.45F + band * 0.72F;
        const float x = std::cos(ang) * rad;
        const float z = std::sin(ang) * rad;
        ornamentPhase[i] = static_cast<float>((rng >> 4) % 1000U) / 1000.0F * TwoPi;
        rng = rng * 1664525U + 1013904223U;
        ornamentSpeed[i] = 1.4F + 2.2F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);
        const Vector3 color = palette[i % 6];

        char name[32];
        std::snprintf(name, sizeof(name), "Ornament_%02d", i);
        GameObject& o = AddRoot(world, roots, name);
        TransformComponent& tr = *o.AddComponent<TransformComponent>();
        tr.SetTranslation({x, height, z});
        const bool whiteOrnament = color.x > 0.9F && color.y > 0.9F && color.z > 0.9F;
        tr.SetUniformScale(
                whiteOrnament ? (0.86F + 0.18F * static_cast<float>(i % 3))
                              : (1.05F + 0.25F * static_cast<float>(i % 3)));
        o.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, color);
        ornamentMats[i] = o.AddComponent<MaterialComponent>();
        ornamentMats[i]->SetTint(color);
        ornamentMats[i]->SetMetallic(0.72F);
        ornamentMats[i]->SetRoughness(0.22F);
        ornamentMats[i]->SetEmissive(color, 2.4F);
        ornamentMats[i]->SetShadingModel(SceneShadingModel::Unlit);
    }

    // Spiral garland lights
    for (int i = 0; i < kGarlandCount; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kGarlandCount - 1);
        const float ang = t * TwoPi * 5.2F;
        const float height = 1.8F + t * 8.6F;
        const float rad = 4.6F * (1.0F - t * 0.74F);
        const Vector3 color = palette[i % 6];
        garlandPhase[i] = t * TwoPi * 3.0F;

        char name[32];
        std::snprintf(name, sizeof(name), "Garland_%02d", i);
        GameObject& bead = AddRoot(world, roots, name);
        TransformComponent& tr = *bead.AddComponent<TransformComponent>();
        tr.SetTranslation({std::cos(ang) * rad, height, std::sin(ang) * rad});
        const bool whiteGarland = color.x > 0.9F && color.y > 0.9F && color.z > 0.9F;
        tr.SetUniformScale(whiteGarland ? 0.44F : 0.55F);
        bead.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, color);
        garlandMats[i] = bead.AddComponent<MaterialComponent>();
        garlandMats[i]->SetTint(color);
        garlandMats[i]->SetEmissive(color, 4.5F);
        garlandMats[i]->SetMetallic(0.0F);
        garlandMats[i]->SetRoughness(0.4F);
        garlandMats[i]->SetShadingModel(SceneShadingModel::Unlit);
    }

    // Unlit saturated bulbs so hues stay distinct (HDR emissive was clipping toward white).
    const Vector3 bulbPalette[] = {
            {1.0F, 0.0F, 0.0F},
            {0.0F, 1.0F, 0.05F},
            {0.0F, 0.2F, 1.0F},
            {1.0F, 0.95F, 0.0F},
            {1.0F, 0.35F, 0.0F},
            {1.0F, 0.0F, 0.75F},
            {0.0F, 1.0F, 1.0F},
            {0.55F, 0.0F, 1.0F},
    };
    for (int i = 0; i < kBulbCount; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kBulbCount);
        const float ang = t * TwoPi * 6.0F + 0.4F * static_cast<float>(i % 3);
        const float height = 1.8F + t * 8.8F;
        const float rad = 4.9F * (1.0F - t * 0.78F);
        const Vector3 color = bulbPalette[i % 8];
        bulbPhase[i] = Rand01(rng) * TwoPi;
        bulbSpeed[i] = 1.4F + 4.2F * Rand01(rng);
        bulbScale[i] = 0.36F + 0.22F * Rand01(rng);
        bulbColor[i] = color;

        char name[32];
        std::snprintf(name, sizeof(name), "LightBulb_%02d", i);
        GameObject& bulb = AddRoot(world, roots, name);
        TransformComponent& tr = *bulb.AddComponent<TransformComponent>();
        tr.SetTranslation({std::cos(ang) * rad, height, std::sin(ang) * rad});
        tr.SetUniformScale(bulbScale[i]);
        bulb.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, color);
        bulbMats[i] = bulb.AddComponent<MaterialComponent>();
        bulbMats[i]->SetTint(color);
        bulbMats[i]->SetEmissive(color, 2.2F);
        bulbMats[i]->SetMetallic(0.0F);
        bulbMats[i]->SetRoughness(0.35F);
        bulbMats[i]->SetShadingModel(SceneShadingModel::Unlit);
        bulbLights[i] = bulb.AddComponent<PointLightComponent>();
        bulbLights[i]->SetColor(color);
        bulbLights[i]->SetIntensity(8.0F);
        bulbLights[i]->SetRange(7.2F);
        bulbLights[i]->SetCastsShadow(false);

        char haloName[32];
        std::snprintf(haloName, sizeof(haloName), "LightBulbGlow_%02d", i);
        GameObject& halo = AddRoot(world, roots, haloName);
        bulbHaloTr[i] = halo.AddComponent<TransformComponent>();
        bulbHaloTr[i]->SetTranslation({std::cos(ang) * rad, height, std::sin(ang) * rad});
        bulbHaloTr[i]->SetUniformScale(bulbScale[i] * 1.38F);
        halo.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, color);
        bulbHaloMats[i] = halo.AddComponent<MaterialComponent>();
        bulbHaloMats[i]->SetTint(color);
        bulbHaloMats[i]->SetEmissive(color, 1.6F);
        bulbHaloMats[i]->SetMetallic(0.0F);
        bulbHaloMats[i]->SetRoughness(1.0F);
        bulbHaloMats[i]->SetShadingModel(SceneShadingModel::Unlit);
        bulbHaloMats[i]->SetOpacity(0.16F);
        bulbHaloMats[i]->SetAlphaBlend(true);
        bulbHaloMats[i]->SetDoubleSided(true);
    }

    // Candy canes hanging on lower branches
    for (int i = 0; i < 8; ++i) {
        const float ang = static_cast<float>(i) / 8.0F * TwoPi + 0.2F;
        const float rad = 3.5F + 0.45F * static_cast<float>(i % 2);
        char name[32];
        std::snprintf(name, sizeof(name), "CandyCane_%d", i);
        GameObject& cane = AddRoot(world, roots, name);
        TransformComponent& tr = *cane.AddComponent<TransformComponent>();
        tr.SetTranslation({std::cos(ang) * rad, 2.65F, std::sin(ang) * rad});
        tr.SetScale({1.4F, 1.55F, 1.4F});
        cane.AddComponent<MeshComponent>(
                caneMesh, SceneMeshSlot::Custom, (i % 2 == 0) ? Vector3{0.95F, 0.15F, 0.12F} : Vector3{0.95F, 0.95F, 0.95F});
        MaterialComponent* mat = cane.AddComponent<MaterialComponent>();
        mat->SetTint((i % 2 == 0) ? Vector3{0.95F, 0.15F, 0.12F} : Vector3{0.95F, 0.95F, 0.95F});
        mat->SetRoughness(0.35F);
    }

    // Gift boxes under the tree
    struct GiftDef {
        float x, z, sx, sy, sz;
        Vector3 color;
    };
    const GiftDef gifts[] = {
            {-1.6F, 1.2F, 0.9F, 0.7F, 0.9F, {0.85F, 0.12F, 0.12F}},
            {1.8F, 0.9F, 1.1F, 0.55F, 0.8F, {0.12F, 0.45F, 0.85F}},
            {0.2F, -1.7F, 0.75F, 0.85F, 0.75F, {0.15F, 0.55F, 0.22F}},
            {-2.1F, -0.8F, 0.65F, 0.5F, 0.65F, {0.9F, 0.75F, 0.15F}},
            {2.3F, -1.1F, 0.55F, 0.95F, 0.55F, {0.65F, 0.2F, 0.75F}},
    };
    for (int i = 0; i < 5; ++i) {
        char name[32];
        std::snprintf(name, sizeof(name), "Gift_%d", i);
        GameObject& gift = AddRoot(world, roots, name);
        TransformComponent& tr = *gift.AddComponent<TransformComponent>();
        tr.SetTranslation({gifts[i].x, gifts[i].sy * 0.5F, gifts[i].z});
        tr.SetScale({gifts[i].sx, gifts[i].sy, gifts[i].sz});
        gift.AddComponent<MeshComponent>(giftMesh, SceneMeshSlot::UnitCube, gifts[i].color);
        MaterialComponent* mat = gift.AddComponent<MaterialComponent>();
        mat->SetTint(gifts[i].color);
        mat->SetRoughness(0.55F);
        mat->SetMetallic(0.05F);

        // Ribbon bow (small bright cube on top)
        char bowName[32];
        std::snprintf(bowName, sizeof(bowName), "GiftBow_%d", i);
        GameObject& bow = AddRoot(world, roots, bowName);
        TransformComponent& bowTr = *bow.AddComponent<TransformComponent>();
        bowTr.SetTranslation({gifts[i].x, gifts[i].sy + 0.12F, gifts[i].z});
        bowTr.SetUniformScale(0.28F);
        bow.AddComponent<MeshComponent>(giftMesh, SceneMeshSlot::UnitCube, Vector3{1.0F, 0.85F, 0.2F});
        MaterialComponent* bowMat = bow.AddComponent<MaterialComponent>();
        bowMat->SetTint({1.0F, 0.85F, 0.2F});
        bowMat->SetEmissive({1.0F, 0.8F, 0.25F}, 1.2F);
    }

    // Distant twinkling stars on a night dome
    for (int i = 0; i < kStarCount; ++i) {
        rng = rng * 1664525U + 1013904223U;
        const float yaw = (static_cast<float>((rng >> 8) % 1000U) / 1000.0F) * TwoPi;
        rng = rng * 1664525U + 1013904223U;
        const float pitch = 0.15F + 1.15F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);
        const float dist = 42.0F + 18.0F * (static_cast<float>((rng >> 16) % 1000U) / 1000.0F);
        const float cp = std::cos(pitch);
        const Vector3 pos{std::cos(yaw) * cp * dist, std::sin(pitch) * dist + 6.0F, std::sin(yaw) * cp * dist};
        starPhase[i] = static_cast<float>((rng >> 4) % 1000U) / 1000.0F * TwoPi;
        rng = rng * 1664525U + 1013904223U;
        starSpeed[i] = 0.8F + 2.4F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);

        char name[32];
        std::snprintf(name, sizeof(name), "SkyStar_%02d", i);
        GameObject& star = AddRoot(world, roots, name);
        TransformComponent& tr = *star.AddComponent<TransformComponent>();
        tr.SetTranslation(pos);
        tr.SetUniformScale(0.55F + 0.85F * (static_cast<float>((rng >> 16) % 100U) / 100.0F));
        starMeshes[i] = star.AddComponent<MeshComponent>(sphereMesh, SceneMeshSlot::Custom, Vector3{1.0F, 0.97F, 0.9F});
        starMats[i] = star.AddComponent<MaterialComponent>();
        starMats[i]->SetTint({1.0F, 0.97F, 0.9F});
        starMats[i]->SetEmissive({1.0F, 0.97F, 0.88F}, 3.5F);
        starMats[i]->SetRoughness(0.4F);
        starMats[i]->SetMetallic(0.0F);
        starMats[i]->SetShadingModel(SceneShadingModel::Unlit);
    }

    // Jittered sky grid with gentle downward drift and a shared breeze.
    constexpr float kSnowHalf = 18.0F;
    std::uint32_t snowRng = 0x51A7EDu;
    for (int iz = 0; iz < kSnowGrid; ++iz) {
        for (int ix = 0; ix < kSnowGrid; ++ix) {
            const float u = (kSnowGrid == 1) ? 0.5F : static_cast<float>(ix) / static_cast<float>(kSnowGrid - 1);
            const float v = (kSnowGrid == 1) ? 0.5F : static_cast<float>(iz) / static_cast<float>(kSnowGrid - 1);
            const float x = -kSnowHalf + 2.0F * kSnowHalf * u + (Rand01(snowRng) - 0.5F) * 2.4F;
            const float z = -kSnowHalf + 2.0F * kSnowHalf * v + (Rand01(snowRng) - 0.5F) * 2.4F;
            const float y = 24.5F + 3.5F * Rand01(snowRng);
            const float speedMin = 0.28F + 0.16F * Rand01(snowRng);
            const float speedMax = speedMin + 0.22F + 0.18F * Rand01(snowRng);
            const Vector3 gravity{
                    0.08F + 0.05F * (Rand01(snowRng) - 0.5F),
                    -0.62F - 0.16F * Rand01(snowRng),
                    0.03F + 0.04F * (Rand01(snowRng) - 0.5F)};
            const float rate = 13.0F + 3.0F * Rand01(snowRng);

            char name[32];
            std::snprintf(name, sizeof(name), "SnowSky_%d_%d", ix, iz);
            GameObject& snow = AddRoot(world, roots, name);
            TransformComponent& tr = *snow.AddComponent<TransformComponent>();
            tr.SetTranslation({x, y, z});
            ParticleEmitterComponent* pe = snow.AddComponent<ParticleEmitterComponent>();
            ConfigureSkySnow(*pe, snowflakeTex, rate, speedMin, speedMax, gravity);
            pe->SetStartEndSize(0.16F + 0.10F * Rand01(snowRng), 0.12F + 0.06F * Rand01(snowRng));
            PrewarmEmitter3D(*pe, snow, context, 8.5F);
        }
    }

    cameraPathTime = 0.0F;
    cinematicCamera = true;
    const float startAng = 0.35F;
    camera.position = {std::cos(startAng) * 16.0F, 6.5F, std::sin(startAng) * 16.0F};
    camera.SnapLookAt(lookTarget);
    camera.moveSpeed = 8.5F;
    camera.mouseSensitivity = 0.12F;
    context.GetInput().SetCursorCaptured(false);

    helpHud.Mount(world, "Christmas Tree 3D");
    helpHud.SetDetail("Cinematic fly-around · light bulbs · randomized sky snow");
    helpHud.SetControlHints("C toggle free-fly · WASD when free · Esc menu · H help");

    if (audioEngine != nullptr) {
        audioEngine->ClearBackgroundMusic();
        audioEngine = nullptr;
    }
    audioEngine = context.TryGetSoundEngine();
    if (audioEngine != nullptr && audioEngine->IsRunning()) {
        if (SharedPtr<SoundClip> bgm = TryLoadSoundClipFromBundledAsset("assets/audio/christmas-music.mp3")) {
            audioEngine->SetBackgroundMusic(bgm, 0.30F, true);
        }
    }
}

void ChristmasTree3DDemo::Unload(GameWorld& world) {
    if (audioEngine != nullptr) {
        audioEngine->ClearBackgroundMusic();
        audioEngine = nullptr;
    }
    helpHud.Unmount(world);
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            world.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    for (int i = 0; i < kStarCount; ++i) {
        starMeshes[i] = nullptr;
        starMats[i] = nullptr;
    }
    for (int i = 0; i < kOrnamentCount; ++i) {
        ornamentMats[i] = nullptr;
    }
    for (int i = 0; i < kGarlandCount; ++i) {
        garlandMats[i] = nullptr;
    }
    for (int i = 0; i < kBulbCount; ++i) {
        bulbMats[i] = nullptr;
        bulbHaloMats[i] = nullptr;
        bulbHaloTr[i] = nullptr;
        bulbLights[i] = nullptr;
    }
    treeStarMat = nullptr;
    treeStarBulbMat = nullptr;
    treeStarTr = nullptr;
    treeStarLight = nullptr;
    skyMesh = {};
    groundMesh = {};
    trunkMesh = {};
    coneMesh = {};
    sphereMesh = {};
    starMesh = {};
    giftMesh = {};
    caneMesh = {};
    foliageTex = {};
    barkTex = {};
    snowGroundTex = {};
    snowflakeTex = {};
}

void ChristmasTree3DDemo::Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world) {
    (void)world;
    const float dt = timing.deltaTimeSeconds;
    elapsed += dt;
    ++animFrame;

    IInput& in = context.GetInput();
    if (in.IsKeyPressedThisFrame(GLFW_KEY_C)) {
        cinematicCamera = !cinematicCamera;
        context.GetInput().SetCursorCaptured(!cinematicCamera);
        helpHud.SetDetail(cinematicCamera ? "Cinematic fly-around · light bulbs · sky snow"
                                          : "Free-fly · WASD + mouse · C for cinematic");
    }

    if (cinematicCamera) {
        cameraPathTime += dt;
        const float ang = cameraPathTime * 0.22F;
        const float radius = 15.5F + 3.5F * std::sin(cameraPathTime * 0.31F);
        const float height = 4.2F + 3.8F * (0.5F + 0.5F * std::sin(cameraPathTime * 0.27F));
        const float bob = 0.6F * std::sin(cameraPathTime * 0.55F);
        camera.position = {
                std::cos(ang) * radius,
                height + bob,
                std::sin(ang) * radius};
        // Slight look-target sway so angles keep changing around the tree.
        lookTarget = {
                0.6F * std::sin(cameraPathTime * 0.19F),
                4.8F + 1.4F * std::sin(cameraPathTime * 0.23F),
                0.6F * std::cos(cameraPathTime * 0.17F)};
        camera.SnapLookAt(lookTarget);
    } else {
        if (in.IsMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT) || in.IsCursorCaptured()) {
            camera.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
        }
        camera.ProcessMovement(in, dt);
    }

    if (treeStarTr != nullptr) {
        treeStarTr->SetRotation(
                BillboardFacingCamera(treeStarTr->GetLocalTransform().translation, camera.position));
    }

    // Update glow every 3rd frame to keep the cinematic camera smooth.
    if ((animFrame % 3) == 0) {
        for (int i = 0; i < kStarCount; ++i) {
            if (starMats[i] == nullptr) {
                continue;
            }
            const float pulse =
                    0.35F + 0.65F * (0.5F + 0.5F * std::sin(elapsed * starSpeed[i] + starPhase[i]));
            starMats[i]->SetEmissive({1.0F, 0.97F, 0.88F}, 1.5F + 5.5F * pulse);
        }

        for (int i = 0; i < kOrnamentCount; ++i) {
            if (ornamentMats[i] == nullptr) {
                continue;
            }
            const float pulse =
                    0.55F + 0.45F * (0.5F + 0.5F * std::sin(elapsed * ornamentSpeed[i] + ornamentPhase[i]));
            const Vector3 tint = ornamentMats[i]->GetTint();
            ornamentMats[i]->SetEmissive(tint, 1.2F + 3.4F * pulse);
        }

        for (int i = 0; i < kGarlandCount; ++i) {
            if (garlandMats[i] == nullptr) {
                continue;
            }
            const float pulse = 0.4F + 0.6F * (0.5F + 0.5F * std::sin(elapsed * 3.2F + garlandPhase[i]));
            const Vector3 tint = garlandMats[i]->GetTint();
            garlandMats[i]->SetEmissive(tint, 2.0F + 5.0F * pulse);
        }
    }

    // Each bulb blinks on its own frequency, like the 2D ornaments.
    for (int i = 0; i < kBulbCount; ++i) {
        const float wave = 0.5F + 0.5F * std::sin(elapsed * bulbSpeed[i] + bulbPhase[i]);
        const float blink = wave * wave;
        const float glow = 0.10F + 0.90F * blink;
        const Vector3 lit = bulbColor[i] * glow;
        if (bulbMats[i] != nullptr) {
            bulbMats[i]->SetTint(lit);
            bulbMats[i]->SetEmissive(bulbColor[i], 0.15F + 2.4F * blink);
        }
        if (bulbLights[i] != nullptr) {
            bulbLights[i]->SetIntensity(0.25F + 11.5F * blink);
            bulbLights[i]->SetRange(4.4F + 3.6F * blink);
        }
        if (bulbHaloMats[i] != nullptr) {
            bulbHaloMats[i]->SetTint(lit);
            bulbHaloMats[i]->SetEmissive(bulbColor[i], 0.1F + 1.8F * blink);
            bulbHaloMats[i]->SetOpacity(0.02F + 0.22F * blink);
        }
        if (bulbHaloTr[i] != nullptr) {
            bulbHaloTr[i]->SetUniformScale(bulbScale[i] * (1.12F + 0.42F * blink));
        }
    }

    {
        const float wave = 0.5F + 0.5F * std::sin(elapsed * 2.8F);
        const float blink = wave * wave;
        const Vector3 starYellow{1.0F, 0.86F, 0.18F};
        const Vector3 lit = starYellow * (0.18F + 0.82F * blink);
        if (treeStarMat != nullptr) {
            treeStarMat->SetTint(lit);
            treeStarMat->SetEmissive(starYellow, 0.35F + 3.2F * blink);
        }
        if (treeStarBulbMat != nullptr) {
            treeStarBulbMat->SetTint(lit);
            treeStarBulbMat->SetEmissive(starYellow, 0.25F + 3.4F * blink);
        }
        if (treeStarLight != nullptr) {
            treeStarLight->SetIntensity(0.6F + 12.0F * blink);
            treeStarLight->SetRange(12.0F + 7.0F * blink);
        }
    }

    helpHud.Update(timing, context);
}

void ChristmasTree3DDemo::Render(Scene& scene, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
    const Matrix4 proj = Matrix4::PerspectiveVulkan(DegreesToRadians(60.0F), aspect, 0.1F, 320.0F);
    const Matrix4 view = camera.ViewMatrix();
    const Matrix4 viewProj = proj * view;

    Vector3 pr{};
    Vector3 pu{};
    const Vector3 forward = camera.Forward();
    pr = Vector3::Cross(Vector3::UnitY, forward);
    if (pr.LengthSquared() < 1.0e-6F) {
        pr = Vector3::UnitX;
    } else {
        pr = pr.Normalized();
    }
    pu = Vector3::Cross(forward, pr).Normalized();

    LitSceneSubmitOptions opts{};
    opts.WithDirectionalLight(
                    Vector3{0.15F, 0.95F, 0.25F}.Normalized(),
                    Vector3{0.08F, 0.1F, 0.22F},
                    0.04F)
            .WithAmbient({0.002F, 0.003F, 0.012F})
            .WithParticles(true, pr, pu)
            .WithSceneForCulling(&scene);
    DemoSubmitLitSceneWithHud(world, context, viewProj, camera.position, opts, helpHud);
}

}  // namespace Afire
