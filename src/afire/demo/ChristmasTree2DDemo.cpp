#include "afire/demo/ChristmasTree2DDemo.hpp"

#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/lighting/PointLight2DComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/SpriteLighting2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Constants.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/vfx/VfxLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace Afire {

namespace {

GameObject& AddRoot(GameWorld& world, Array<GameObject*>& roots, const char* name) {
    GameObject* go = world.Entities().Create();
    go->GetName() = Utf8String(name);
    roots.PushBack(go);
    return *go;
}

void PutRgba(Array<std::uint8_t>& px, const std::uint32_t w, const std::uint32_t x, const std::uint32_t y,
             const float r, const float g, const float b, const float a) {
    if (x >= w) {
        return;
    }
    const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 4U;
    if (i + 3U >= px.GetSize()) {
        return;
    }
    const float srcA = std::clamp(a, 0.0F, 1.0F);
    const float dstA = static_cast<float>(px[i + 3U]) / 255.0F;
    const float outA = srcA + dstA * (1.0F - srcA);
    if (outA <= 1.0e-4F) {
        return;
    }
    const float inv = 1.0F / outA;
    const float dstR = static_cast<float>(px[i + 0U]) / 255.0F;
    const float dstG = static_cast<float>(px[i + 1U]) / 255.0F;
    const float dstB = static_cast<float>(px[i + 2U]) / 255.0F;
    const float outR = (std::clamp(r, 0.0F, 1.0F) * srcA + dstR * dstA * (1.0F - srcA)) * inv;
    const float outG = (std::clamp(g, 0.0F, 1.0F) * srcA + dstG * dstA * (1.0F - srcA)) * inv;
    const float outB = (std::clamp(b, 0.0F, 1.0F) * srcA + dstB * dstA * (1.0F - srcA)) * inv;
    px[i + 0U] = static_cast<std::uint8_t>(std::clamp(outR, 0.0F, 1.0F) * 255.0F + 0.5F);
    px[i + 1U] = static_cast<std::uint8_t>(std::clamp(outG, 0.0F, 1.0F) * 255.0F + 0.5F);
    px[i + 2U] = static_cast<std::uint8_t>(std::clamp(outB, 0.0F, 1.0F) * 255.0F + 0.5F);
    px[i + 3U] = static_cast<std::uint8_t>(std::clamp(outA, 0.0F, 1.0F) * 255.0F + 0.5F);
}

void FillSoftCircle(
        Array<std::uint8_t>& px,
        const std::uint32_t w,
        const std::uint32_t h,
        const float cx,
        const float cy,
        const float radius,
        const float soft,
        const float r,
        const float g,
        const float b,
        const float a) {
    const int x0 = std::max(0, static_cast<int>(cx - radius - soft - 1.0F));
    const int y0 = std::max(0, static_cast<int>(cy - radius - soft - 1.0F));
    const int x1 = std::min(static_cast<int>(w) - 1, static_cast<int>(cx + radius + soft + 1.0F));
    const int y1 = std::min(static_cast<int>(h) - 1, static_cast<int>(cy + radius + soft + 1.0F));
    const float outer = radius + soft;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const float dx = static_cast<float>(x) + 0.5F - cx;
            const float dy = static_cast<float>(y) + 0.5F - cy;
            const float d = std::sqrt(dx * dx + dy * dy);
            float cover = 0.0F;
            if (d <= radius) {
                cover = 1.0F;
            } else if (d < outer && soft > 1.0e-4F) {
                cover = 1.0F - (d - radius) / soft;
            }
            if (cover > 0.0F) {
                PutRgba(px, w, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), r, g, b, a * cover);
            }
        }
    }
}

void FillSoftTriangle(
        Array<std::uint8_t>& px,
        const std::uint32_t w,
        const std::uint32_t h,
        const float ax,
        const float ay,
        const float bx,
        const float by,
        const float cx,
        const float cy,
        const float r,
        const float g,
        const float b,
        const float a,
        const float edgeSoft = 1.6F) {
    const float minX = std::min(ax, std::min(bx, cx)) - edgeSoft - 1.0F;
    const float maxX = std::max(ax, std::max(bx, cx)) + edgeSoft + 1.0F;
    const float minY = std::min(ay, std::min(by, cy)) - edgeSoft - 1.0F;
    const float maxY = std::max(ay, std::max(by, cy)) + edgeSoft + 1.0F;
    const int x0 = std::max(0, static_cast<int>(minX));
    const int y0 = std::max(0, static_cast<int>(minY));
    const int x1 = std::min(static_cast<int>(w) - 1, static_cast<int>(maxX));
    const int y1 = std::min(static_cast<int>(h) - 1, static_cast<int>(maxY));

    const auto edge = [](float x0v, float y0v, float x1v, float y1v, float px, float py) noexcept {
        return (px - x0v) * (y1v - y0v) - (py - y0v) * (x1v - x0v);
    };
    const float area = edge(ax, ay, bx, by, cx, cy);
    if (std::fabs(area) < 1.0e-4F) {
        return;
    }
    const float invArea = 1.0F / area;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const float sampX = static_cast<float>(x) + 0.5F;
            const float sampY = static_cast<float>(y) + 0.5F;
            const float w0 = edge(bx, by, cx, cy, sampX, sampY) * invArea;
            const float w1 = edge(cx, cy, ax, ay, sampX, sampY) * invArea;
            const float w2 = edge(ax, ay, bx, by, sampX, sampY) * invArea;
            const float minW = std::min(w0, std::min(w1, w2));
            float cover = 0.0F;
            if (minW >= 0.0F) {
                cover = 1.0F;
                if (edgeSoft > 1.0e-4F) {
                    // Approximate AA via barycentric distance to edge.
                    const float dEdge = minW * std::fabs(area) /
                                        std::max(1.0F, std::sqrt((bx - cx) * (bx - cx) + (by - cy) * (by - cy)));
                    if (dEdge < edgeSoft) {
                        cover = std::clamp(dEdge / edgeSoft, 0.15F, 1.0F);
                    }
                }
            } else if (minW > -0.02F) {
                cover = 0.35F;
            }
            if (cover > 0.0F) {
                // Soft vertical shading: darker toward base of triangle.
                const float shade =
                        0.78F + 0.22F * std::clamp((maxY - sampY) / std::max(1.0F, maxY - minY), 0.0F, 1.0F);
                PutRgba(px, w, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), r * shade, g * shade,
                        b * shade, a * cover);
            }
        }
    }
}

SharedPtr<Texture2D> MakeNightSkyTexture() {
    constexpr std::uint32_t w = 512;
    constexpr std::uint32_t h = 512;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * h * 4U);
    for (std::uint32_t y = 0; y < h; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(h - 1U);
        // Top: deep indigo / near-black; bottom: soft blue dusk near horizon.
        const float r = 0.02F + 0.04F * t + 0.03F * t * t;
        const float g = 0.03F + 0.05F * t + 0.06F * t * t;
        const float b = 0.08F + 0.10F * t + 0.12F * t * t;
        for (std::uint32_t x = 0; x < w; ++x) {
            const float noise =
                    0.015F * std::sin(static_cast<float>(x) * 0.07F + static_cast<float>(y) * 0.03F) *
                    std::cos(static_cast<float>(y) * 0.05F);
            PutRgba(px, w, x, y, r + noise, g + noise * 0.7F, b + noise * 0.5F, 1.0F);
        }
    }
    // Soft moon glow.
    FillSoftCircle(px, w, h, 390.0F, 110.0F, 28.0F, 42.0F, 0.75F, 0.82F, 1.0F, 0.35F);
    FillSoftCircle(px, w, h, 390.0F, 110.0F, 14.0F, 8.0F, 0.95F, 0.97F, 1.0F, 0.95F);

    // Baked distant stars (static) — animated ones are separate sprites.
    std::uint32_t rng = 0xC001D00Du;
    for (int i = 0; i < 90; ++i) {
        rng = rng * 1664525U + 1013904223U;
        const float sx = static_cast<float>((rng >> 8) % w);
        rng = rng * 1664525U + 1013904223U;
        const float sy = static_cast<float>((rng >> 8) % (h * 3U / 4U));
        rng = rng * 1664525U + 1013904223U;
        const float bright = 0.45F + 0.55F * (static_cast<float>((rng >> 16) & 255U) / 255.0F);
        const float rad = 0.6F + 1.4F * (static_cast<float>((rng >> 8) & 255U) / 255.0F);
        FillSoftCircle(px, w, h, sx, sy, rad * 0.35F, rad, 0.92F, 0.95F, 1.0F, 0.55F * bright);
    }

    Texture2D tex{Utf8String("ChristmasTree2D/Sky")};
    tex.SetPixels(w, h, MoveTemp(px));
    tex.SetSceneUploadNearest(false);
    return MakeShared<Texture2D>(MoveTemp(tex));
}

SharedPtr<Texture2D> MakeGroundTexture() {
    constexpr std::uint32_t w = 512;
    constexpr std::uint32_t h = 160;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * h * 4U);
    for (std::uint32_t y = 0; y < h; ++y) {
        for (std::uint32_t x = 0; x < w; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(w - 1U);
            const float ny = static_cast<float>(y) / static_cast<float>(h - 1U);
            // Soft snow hills — opaque below a wavy silhouette.
            const float hill =
                    0.42F + 0.12F * std::sin(nx * 6.2F) + 0.08F * std::sin(nx * 13.0F + 1.2F) +
                    0.05F * std::sin(nx * 27.0F);
            float cover = 0.0F;
            if (ny > hill) {
                cover = 1.0F;
            } else if (ny > hill - 0.08F) {
                cover = (ny - (hill - 0.08F)) / 0.08F;
            }
            if (cover <= 0.0F) {
                continue;
            }
            const float shade = 0.88F + 0.12F * (1.0F - ny);
            PutRgba(px, w, x, y, 0.92F * shade, 0.95F * shade, 1.0F * shade, cover);
        }
    }
    Texture2D tex{Utf8String("ChristmasTree2D/Ground")};
    tex.SetPixels(w, h, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

SharedPtr<Texture2D> MakeTreeTexture() {
    constexpr std::uint32_t w = 256;
    constexpr std::uint32_t h = 384;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * h * 4U);

    const float midX = static_cast<float>(w) * 0.5F;
    // Trunk
    for (std::uint32_t y = h - 70U; y < h - 8U; ++y) {
        for (std::uint32_t x = static_cast<std::uint32_t>(midX) - 14U; x < static_cast<std::uint32_t>(midX) + 14U;
             ++x) {
            const float shade = 0.55F + 0.25F * (static_cast<float>(x) - (midX - 14.0F)) / 28.0F;
            PutRgba(px, w, x, y, 0.38F * shade, 0.22F * shade, 0.10F * shade, 1.0F);
        }
    }

    struct Tier {
        float topY;
        float baseY;
        float halfWidth;
        float r, g, b;
    };
    const Tier tiers[] = {
            {42.0F, 118.0F, 52.0F, 0.12F, 0.42F, 0.22F},
            {88.0F, 178.0F, 78.0F, 0.10F, 0.38F, 0.20F},
            {138.0F, 248.0F, 104.0F, 0.09F, 0.34F, 0.18F},
            {198.0F, 318.0F, 126.0F, 0.08F, 0.30F, 0.16F},
    };
    for (const Tier& t : tiers) {
        FillSoftTriangle(
                px, w, h, midX, t.topY, midX - t.halfWidth, t.baseY, midX + t.halfWidth, t.baseY, t.r, t.g, t.b, 1.0F,
                2.2F);
        // Lighter highlight ridge
        FillSoftTriangle(
                px, w, h, midX, t.topY + 6.0F, midX - t.halfWidth * 0.35F, t.baseY - 18.0F,
                midX + t.halfWidth * 0.18F, t.baseY - 22.0F, t.r + 0.08F, t.g + 0.14F, t.b + 0.06F, 0.55F, 2.0F);
    }

    // Garlands (soft arcs of warm lights baked into foliage)
    std::uint32_t rng = 0xA11CEu;
    for (int band = 0; band < 5; ++band) {
        const float by = 95.0F + static_cast<float>(band) * 42.0F;
        const float half = 38.0F + static_cast<float>(band) * 16.0F;
        for (int i = 0; i < 14; ++i) {
            const float u = static_cast<float>(i) / 13.0F;
            const float x = midX + (u * 2.0F - 1.0F) * half;
            const float y = by + 10.0F * std::sin(u * 3.14159F);
            rng = rng * 1664525U + 1013904223U;
            const int hue = static_cast<int>((rng >> 16) % 4U);
            float cr = 1.0F, cg = 0.25F, cb = 0.2F;
            if (hue == 1) {
                cr = 1.0F;
                cg = 0.85F;
                cb = 0.25F;
            } else if (hue == 2) {
                cr = 0.35F;
                cg = 0.75F;
                cb = 1.0F;
            } else if (hue == 3) {
                cr = 0.95F;
                cg = 0.95F;
                cb = 0.98F;
            }
            FillSoftCircle(px, w, h, x, y, 2.2F, 3.5F, cr, cg, cb, 0.95F);
        }
    }

    Texture2D tex{Utf8String("ChristmasTree2D/Tree")};
    tex.SetPixels(w, h, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

SharedPtr<Texture2D> MakeSoftDiscTexture(const char* name, const float r, const float g, const float b) {
    constexpr std::uint32_t s = 64;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    FillSoftCircle(px, s, s, 32.0F, 32.0F, 10.0F, 18.0F, r, g, b, 1.0F);
    Texture2D tex{Utf8String(name)};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

/** Bright 5-point star with soft glow for the tree topper. */
SharedPtr<Texture2D> MakeShiningStarTexture() {
    constexpr std::uint32_t s = 128;
    Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(s) * s * 4U);
    const float cx = 64.0F;
    const float cy = 64.0F;
    FillSoftCircle(px, s, s, cx, cy, 10.0F, 42.0F, 1.0F, 0.85F, 0.35F, 0.55F);
    FillSoftCircle(px, s, s, cx, cy, 6.0F, 14.0F, 1.0F, 0.95F, 0.55F, 0.9F);

    // 5-point star as filled wedges via soft triangles
    for (int tip = 0; tip < 5; ++tip) {
        const float a0 = -HalfPi + static_cast<float>(tip) * (TwoPi / 5.0F);
        const float a1 = a0 + TwoPi / 10.0F;
        const float a2 = a0 + TwoPi / 5.0F;
        const float ox = cx + std::cos(a0) * 48.0F;
        const float oy = cy + std::sin(a0) * 48.0F;
        const float ix0 = cx + std::cos(a1) * 18.0F;
        const float iy0 = cy + std::sin(a1) * 18.0F;
        const float ix1 = cx + std::cos(a2 - TwoPi / 10.0F) * 18.0F;
        const float iy1 = cy + std::sin(a2 - TwoPi / 10.0F) * 18.0F;
        FillSoftTriangle(px, s, s, ox, oy, ix0, iy0, cx, cy, 1.0F, 0.92F, 0.4F, 1.0F, 1.4F);
        FillSoftTriangle(px, s, s, ox, oy, cx, cy, ix1, iy1, 1.0F, 0.95F, 0.5F, 1.0F, 1.4F);
    }
    // Long cross beams
    for (int i = -56; i <= 56; ++i) {
        const float t = 1.0F - std::fabs(static_cast<float>(i)) / 56.0F;
        const float a = 0.75F * t * t;
        PutRgba(px, s, static_cast<std::uint32_t>(cx + static_cast<float>(i)), static_cast<std::uint32_t>(cy), 1.0F,
                0.95F, 0.55F, a);
        PutRgba(px, s, static_cast<std::uint32_t>(cx), static_cast<std::uint32_t>(cy + static_cast<float>(i)), 1.0F,
                0.95F, 0.55F, a * 0.9F);
    }
    FillSoftCircle(px, s, s, cx, cy, 5.0F, 4.0F, 1.0F, 1.0F, 0.92F, 1.0F);

    Texture2D tex{Utf8String("ChristmasTree2D/ShiningStar")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

void PrewarmEmitter(ParticleEmitterComponent& pe, GameObject& owner, IEngineContext& context, const float seconds) {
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
    FillSoftCircle(px, s, s, 16.0F, 16.0F, 3.5F, 8.0F, 0.98F, 0.99F, 1.0F, 0.95F);
    for (int a = 0; a < 6; ++a) {
        const float ang = static_cast<float>(a) * 3.14159265F / 3.0F;
        for (int d = 1; d <= 10; ++d) {
            const float t = 1.0F - static_cast<float>(d) / 10.0F;
            const float x = 16.0F + std::cos(ang) * static_cast<float>(d);
            const float y = 16.0F + std::sin(ang) * static_cast<float>(d);
            PutRgba(px, s, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 0.98F, 0.99F, 1.0F,
                    0.7F * t);
        }
    }
    Texture2D tex{Utf8String("ChristmasTree2D/Snowflake")};
    tex.SetPixels(s, s, MoveTemp(px));
    return MakeShared<Texture2D>(MoveTemp(tex));
}

}  // namespace

void ChristmasTree2DDemo::Load(GameWorld& world, IEngineContext& context) {
    Unload(world);
    elapsed = 0.0F;
    treeStarPhase = 0.0F;
    animFrame = 0;
    // Zoomed-in start so snow spawners above the frustum stay out of view.
    camera.position = {0.0F, 0.15F, 0.0F};
    camera.halfExtentY = 4.2F;

    SharedPtr<Texture2D> skyTex = MakeNightSkyTexture();
    SharedPtr<Texture2D> groundTex = MakeGroundTexture();
    SharedPtr<Texture2D> treeTex = MakeTreeTexture();
    SharedPtr<Texture2D> starDisc = MakeSoftDiscTexture("ChristmasTree2D/StarDisc", 0.95F, 0.97F, 1.0F);
    SharedPtr<Texture2D> ornamentDisc = MakeSoftDiscTexture("ChristmasTree2D/Ornament", 1.0F, 1.0F, 1.0F);
    SharedPtr<Texture2D> snowflake = MakeSnowflakeTexture();
    SharedPtr<Texture2D> shiningStar = MakeShiningStarTexture();

    world.Assets().RegisterTexture(skyTex, "afire/christmas_tree_2d/sky");
    world.Assets().RegisterTexture(groundTex, "afire/christmas_tree_2d/ground");
    world.Assets().RegisterTexture(treeTex, "afire/christmas_tree_2d/tree");
    world.Assets().RegisterTexture(starDisc, "afire/christmas_tree_2d/star_disc");
    world.Assets().RegisterTexture(ornamentDisc, "afire/christmas_tree_2d/ornament");
    world.Assets().RegisterTexture(snowflake, "afire/christmas_tree_2d/snowflake");
    world.Assets().RegisterTexture(shiningStar, "afire/christmas_tree_2d/shining_star");

    GameObject& sky = AddRoot(world, roots, "NightSky");
    TransformComponent& skyTr = *sky.AddComponent<TransformComponent>();
    skyTr.SetTranslation({0.0F, 0.8F, -0.08F});
    skyTr.SetScale({18.0F, 12.0F, 1.0F});
    sky.AddComponent<SpriteComponent>(skyTex, Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, -100);

    // Twinkling star field
    std::uint32_t rng = 0x5EEDFACEu;
    for (int i = 0; i < kSkyStarCount; ++i) {
        rng = rng * 1664525U + 1013904223U;
        const float x = -7.5F + 15.0F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);
        rng = rng * 1664525U + 1013904223U;
        const float y = -0.2F + 5.8F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);
        rng = rng * 1664525U + 1013904223U;
        const float scale = 0.08F + 0.22F * (static_cast<float>((rng >> 16) % 1000U) / 1000.0F);
        skyStarPhase[i] = static_cast<float>((rng >> 4) % 1000U) / 1000.0F * 6.28318F;
        rng = rng * 1664525U + 1013904223U;
        skyStarSpeed[i] = 1.2F + 2.8F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);

        char name[32];
        std::snprintf(name, sizeof(name), "SkyStar_%02d", i);
        GameObject& star = AddRoot(world, roots, name);
        TransformComponent& tr = *star.AddComponent<TransformComponent>();
        tr.SetTranslation({x, y, -0.04F});
        tr.SetUniformScale(scale);
        skyStars[i] = star.AddComponent<SpriteComponent>(
                starDisc, Vector4{1.0F, 1.0F, 1.0F, 0.85F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, -40);
    }

    GameObject& ground = AddRoot(world, roots, "SnowGround");
    TransformComponent& groundTr = *ground.AddComponent<TransformComponent>();
    groundTr.SetTranslation({0.0F, -4.35F, -0.02F});
    groundTr.SetScale({16.0F, 3.2F, 1.0F});
    ground.AddComponent<SpriteComponent>(
            groundTex, Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, -20);

    GameObject& tree = AddRoot(world, roots, "ChristmasTree");
    TransformComponent& treeTr = *tree.AddComponent<TransformComponent>();
    treeTr.SetTranslation({0.0F, -0.35F, 0.0F});
    treeTr.SetScale({4.2F, 6.4F, 1.0F});
    // Flip V so image-space tip (low Y in the pixel buffer) maps to world +Y.
    tree.AddComponent<SpriteComponent>(
            treeTex, Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Vector4{0.0F, 1.0F, 1.0F, 0.0F}, 10);
    tree.AddComponent<SpriteLighting2DComponent>(
            SpriteLighting2DMode::PointSoft, Vector4{0.30F, 0.95F, 0.0F, 0.0F});

    // Soft glow behind the tree
    GameObject& glow = AddRoot(world, roots, "TreeGlow");
    TransformComponent& glowTr = *glow.AddComponent<TransformComponent>();
    glowTr.SetTranslation({0.0F, 0.4F, -0.01F});
    glowTr.SetUniformScale(5.5F);
    glow.AddComponent<SpriteComponent>(
            starDisc, Vector4{0.35F, 0.55F, 0.35F, 0.28F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 5);

    // Ornaments with animated tint
    const Vector4 palette[] = {
            {1.0F, 0.22F, 0.18F, 1.0F},
            {1.0F, 0.85F, 0.2F, 1.0F},
            {0.35F, 0.75F, 1.0F, 1.0F},
            {0.95F, 0.95F, 1.0F, 1.0F},
            {0.85F, 0.35F, 0.95F, 1.0F},
            {0.25F, 0.95F, 0.45F, 1.0F},
    };
    const Vector2 ornamentPos[kOrnamentCount] = {
            {-0.55F, 1.55F}, {0.45F, 1.65F}, {0.0F, 1.15F},  {-1.05F, 0.75F}, {0.95F, 0.85F}, {-0.35F, 0.55F},
            {0.55F, 0.45F},  {-1.35F, 0.05F}, {1.25F, 0.15F}, {-0.75F, -0.15F}, {0.15F, -0.25F}, {0.85F, -0.35F},
            {-1.55F, -0.75F}, {1.45F, -0.65F}, {-0.95F, -1.05F}, {0.35F, -1.15F}, {-0.25F, -1.55F}, {1.05F, -1.45F},
    };
    for (int i = 0; i < kOrnamentCount; ++i) {
        rng = rng * 1664525U + 1013904223U;
        ornamentBaseTint[i] = palette[i % 6];
        ornamentPhase[i] = static_cast<float>((rng >> 4) % 1000U) / 1000.0F * 6.28318F;
        rng = rng * 1664525U + 1013904223U;
        ornamentSpeed[i] = 1.6F + 2.4F * (static_cast<float>((rng >> 8) % 1000U) / 1000.0F);

        char name[32];
        std::snprintf(name, sizeof(name), "Ornament_%02d", i);
        GameObject& o = AddRoot(world, roots, name);
        TransformComponent& tr = *o.AddComponent<TransformComponent>();
        tr.SetTranslation({ornamentPos[i].x, ornamentPos[i].y, 0.02F});
        tr.SetUniformScale(0.28F + 0.06F * static_cast<float>(i % 3));
        ornaments[i] = o.AddComponent<SpriteComponent>(
                ornamentDisc, ornamentBaseTint[i], Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 30);

        char glowName[32];
        std::snprintf(glowName, sizeof(glowName), "OrnamentGlow_%02d", i);
        GameObject& glowObj = AddRoot(world, roots, glowName);
        ornamentGlowTr[i] = glowObj.AddComponent<TransformComponent>();
        ornamentGlowTr[i]->SetTranslation({ornamentPos[i].x, ornamentPos[i].y, 0.018F});
        ornamentGlowTr[i]->SetUniformScale(0.52F + 0.08F * static_cast<float>(i % 3));
        Vector4 glowTint = ornamentBaseTint[i];
        glowTint.w = 0.46F;
        ornamentGlows[i] = glowObj.AddComponent<SpriteComponent>(
                starDisc, glowTint, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 28);

        ornamentLights[i] = o.AddComponent<PointLight2DComponent>(
                Vector3{ornamentBaseTint[i].x, ornamentBaseTint[i].y, ornamentBaseTint[i].z}, 1.9F, 1.35F);
        ornamentLights[i]->SetWorldZ(0.08F);
    }

    constexpr float kStarY = 2.72F;

    // Soft glow halo behind the shining star
    GameObject& starGlow = AddRoot(world, roots, "TreeTopStarGlow");
    TransformComponent& glowStarTr = *starGlow.AddComponent<TransformComponent>();
    glowStarTr.SetTranslation({0.0F, kStarY, 0.025F});
    glowStarTr.SetUniformScale(2.4F);
    treeStarGlow = starGlow.AddComponent<SpriteComponent>(
            starDisc, Vector4{1.0F, 0.85F, 0.35F, 0.45F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 38);

    GameObject& treeStar = AddRoot(world, roots, "TreeTopStar");
    treeStarTr = treeStar.AddComponent<TransformComponent>();
    treeStarTr->SetTranslation({0.0F, kStarY, 0.03F});
    treeStarTr->SetUniformScale(1.35F);
    treeStarSprite = treeStar.AddComponent<SpriteComponent>(
            shiningStar, Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 45);
    treeStarLight = treeStar.AddComponent<PointLight2DComponent>(Vector3{1.0F, 0.88F, 0.38F}, 2.8F, 2.6F);
    treeStarLight->SetWorldZ(0.1F);

    // Evenly spaced sky columns (small jitter) so snowfall covers the whole width.
    std::uint32_t snowRng = 0x51A7EDu;
    for (int i = 0; i < kSnowColumns; ++i) {
        const float u = (kSnowColumns == 1) ? 0.5F : static_cast<float>(i) / static_cast<float>(kSnowColumns - 1);
        snowRng = snowRng * 1664525U + 1013904223U;
        const float jitterX = ((static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F) - 0.5F) * 0.35F;
        const float x = -12.0F + 24.0F * u + jitterX;
        snowRng = snowRng * 1664525U + 1013904223U;
        const float y = 6.35F + 0.55F * (static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F);
        snowRng = snowRng * 1664525U + 1013904223U;
        const float speedMin = 0.16F + 0.10F * (static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F);
        snowRng = snowRng * 1664525U + 1013904223U;
        const float speedMax = speedMin + 0.12F + 0.10F * (static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F);
        snowRng = snowRng * 1664525U + 1013904223U;
        const float drift = -0.06F + 0.12F * (static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F);

        char name[32];
        std::snprintf(name, sizeof(name), "Snowfall_%02d", i);
        GameObject& snow = AddRoot(world, roots, name);
        TransformComponent& snowTr = *snow.AddComponent<TransformComponent>();
        snowTr.SetTranslation({x, y, 0.05F});
        ParticleEmitterComponent* snowPe = snow.AddComponent<ParticleEmitterComponent>();
        VfxLibrary::ApplyBuiltin(VfxBuiltinId::Snow, *snowPe);
        snowPe->SetRenderSpace(ParticleRenderSpace::CameraBillboard);
        snowPe->SetTexture(snowflake);
        snowPe->SetEmissionModuleId("continuous");
        snowPe->SetUseLocalEmission(true);
        snowPe->SetMaxParticles(280);
        snowPe->SetEmissionRate(18.0F + 4.0F * (static_cast<float>((snowRng >> 8) % 1000U) / 1000.0F));
        snowPe->SetEmissionDirection(Vector3{0.08F + drift, -1.0F, 0.0F}.Normalized());
        snowPe->SetSpreadAngleRadians(0.28F);
        snowPe->SetSpeedRange(speedMin, speedMax);
        snowPe->SetStartEndSize(0.062F, 0.048F);
        snowPe->SetLifetime(9.5F, 12.0F);
        snowPe->SetGravity({0.04F + drift * 0.4F, -0.18F - 0.05F * speedMin, 0.0F});
        snowPe->SetStartEndColor(Vector4{1.0F, 1.0F, 1.0F, 0.96F}, Vector4{0.94F, 0.97F, 1.0F, 0.12F});
        PrewarmEmitter(*snowPe, snow, context, 6.5F);
    }

    helpHud.Mount(world, "Christmas Tree");
    helpHud.SetDetail("Night sky · shining star · snowfall · glowing ornament lights");
    helpHud.SetControlHints("Scroll zoom · Esc menu · H help");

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

void ChristmasTree2DDemo::Unload(GameWorld& world) {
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
    for (int i = 0; i < kSkyStarCount; ++i) {
        skyStars[i] = nullptr;
    }
    for (int i = 0; i < kOrnamentCount; ++i) {
        ornaments[i] = nullptr;
        ornamentGlows[i] = nullptr;
        ornamentGlowTr[i] = nullptr;
        ornamentLights[i] = nullptr;
    }
    treeStarSprite = nullptr;
    treeStarGlow = nullptr;
    treeStarTr = nullptr;
    treeStarLight = nullptr;
}

void ChristmasTree2DDemo::Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world) {
    (void)world;
    const float dt = timing.deltaTimeSeconds;
    elapsed += dt;
    ++animFrame;

    IInput& in = context.GetInput();
    if (std::fabs(in.GetScrollDeltaY()) > 1.0e-4F) {
        // Keep snow spawners (y≥6.2) above the top of the view.
        camera.halfExtentY = std::clamp(camera.halfExtentY - in.GetScrollDeltaY() * 0.1F, 2.8F, 5.0F);
    }

    // Throttle tint updates for smoother frame times.
    if ((animFrame & 1) == 0) {
        for (int i = 0; i < kSkyStarCount; ++i) {
            if (skyStars[i] == nullptr) {
                continue;
            }
            const float pulse =
                    0.35F + 0.65F * (0.5F + 0.5F * std::sin(elapsed * skyStarSpeed[i] + skyStarPhase[i]));
            skyStars[i]->SetTint(Vector4{1.0F, 0.97F, 0.88F, pulse});
        }

        for (int i = 0; i < kOrnamentCount; ++i) {
            if (ornaments[i] == nullptr) {
                continue;
            }
            const float pulse =
                    0.55F + 0.45F * (0.5F + 0.5F * std::sin(elapsed * ornamentSpeed[i] + ornamentPhase[i]));
            Vector4 tint = ornamentBaseTint[i];
            const float boost = 0.75F + 0.55F * pulse;
            tint.x = std::min(1.0F, tint.x * boost);
            tint.y = std::min(1.0F, tint.y * boost);
            tint.z = std::min(1.0F, tint.z * boost);
            tint.w = 0.75F + 0.25F * pulse;
            ornaments[i]->SetTint(tint);
        }
    }

    // Each ornament is a colored light source with a pulsing shine.
    if ((animFrame & 1) == 0) {
        for (int i = 0; i < kOrnamentCount; ++i) {
            const float pulse =
                    0.45F + 0.55F * (0.5F + 0.5F * std::sin(elapsed * ornamentSpeed[i] + ornamentPhase[i]));
            if (ornamentGlows[i] != nullptr) {
                Vector4 glowTint = ornamentBaseTint[i];
                glowTint.w = 0.22F + 0.42F * pulse;
                ornamentGlows[i]->SetTint(glowTint);
            }
            if (ornamentGlowTr[i] != nullptr) {
                ornamentGlowTr[i]->SetUniformScale(0.42F + 0.22F * pulse);
            }
            if (ornamentLights[i] != nullptr) {
                ornamentLights[i]->SetIntensity(0.85F + 2.1F * pulse);
                ornamentLights[i]->SetRange(1.05F + 0.55F * pulse);
            }
        }
    }

    treeStarPhase += dt * 2.8F;
    const float pulse = 0.7F + 0.3F * (0.5F + 0.5F * std::sin(treeStarPhase));
    if (treeStarSprite != nullptr) {
        treeStarSprite->SetTint(Vector4{1.0F, 0.95F + 0.05F * pulse, 0.55F + 0.35F * pulse, 1.0F});
    }
    if (treeStarGlow != nullptr) {
        treeStarGlow->SetTint(Vector4{1.0F, 0.82F, 0.28F, 0.28F + 0.35F * pulse});
    }
    if (treeStarTr != nullptr) {
        treeStarTr->SetUniformScale(1.2F + 0.28F * pulse);
    }
    if (treeStarLight != nullptr) {
        treeStarLight->SetIntensity(1.8F + 2.2F * pulse);
        treeStarLight->SetRange(2.1F + 0.8F * pulse);
    }

    helpHud.Update(timing, context);
}

void ChristmasTree2DDemo::Render(Scene& /*scene*/, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    if (fbW <= 0) {
        fbW = 1;
    }
    if (fbH <= 0) {
        fbH = 1;
    }
    const Matrix4 viewProj = camera.ViewProjection(static_cast<float>(fbW), static_cast<float>(fbH));
    Vector3 pr{};
    Vector3 pu{};
    camera.BillboardBasisWorld(pr, pu);
    LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Vector3{0.35F, 0.75F, 0.55F}.Normalized(),
                    Vector3{0.72F, 0.82F, 1.0F},
                    0.35F)
            .WithAmbient(Vector3{0.04F, 0.05F, 0.09F})
            .WithParticles(true, pr, pu)
            .WithSpriteSortMode(SceneSpriteSortMode::SortOrderThenWorldY);
    world.Rendering().SubmitLit(context, viewProj, camera.position, litOptions);

    SceneRenderParams* sceneParams = nullptr;
    if (context.TryGetMutableSceneRenderParams(sceneParams) && sceneParams != nullptr) {
        helpHud.PatchSceneRenderParams(*sceneParams, world);
    }
}

}  // namespace Afire
