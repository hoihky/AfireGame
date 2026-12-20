#include "afire/agent/bake/JsonParamBakePipeline.hpp"

#include "afire/agent/AgentProvenance.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace Afire {
namespace {

[[nodiscard]] bool LooksLikeJsonObject(const Utf8String& text) {
    const char* s = text.CStr();
    while (*s == ' ' || *s == '\n' || *s == '\t' || *s == '\r') {
        ++s;
    }
    return *s == '{';
}

[[nodiscard]] Utf8String DefaultJsonFor(const AgentModality modality) {
    switch (modality) {
        case AgentModality::Texture:
            return Utf8String("{\"width\":64,\"height\":64,\"kind\":\"checker\"}");
        case AgentModality::Material:
            return Utf8String("{\"metallic\":0.0,\"roughness\":0.6,\"albedo\":[0.7,0.7,0.7]}");
        case AgentModality::Vfx:
            return Utf8String("{\"emitters\":[{\"rate\":20,\"lifetime\":1.0}]}");
        case AgentModality::Audio:
            return Utf8String("{\"kind\":\"procedural\",\"preset\":\"click\"}");
        case AgentModality::WorldParams:
            return Utf8String("{\"terrain\":{\"amplitude\":12},\"foliageDensity\":0.4}");
        case AgentModality::Scene:
            return Utf8String("{\"ops\":[{\"op\":\"spawn\",\"prefab\":\"generated/passthrough_crate\"}]}");
        case AgentModality::Tilemap:
            return Utf8String("{\"width\":16,\"height\":16,\"tile\":\"floor\"}");
        case AgentModality::Prefab:
            return Utf8String("{\"mesh\":\"mesh.glb\",\"collider\":\"box\"}");
        case AgentModality::Sprite:
            return Utf8String("{\"frames\":1,\"fps\":8}");
        case AgentModality::Animation:
            return Utf8String("{\"clip\":\"Idle\",\"frames\":30}");
        case AgentModality::EnvironmentVolume:
            return Utf8String("{\"fogDensity\":0.02,\"exposure\":1.0}");
        default:
            return Utf8String("{}");
    }
}

}  // namespace

JsonParamBakePipeline::JsonParamBakePipeline(const AgentModality modalityIn, const char* fileExtension)
    : modality(modalityIn), extension(Utf8String(fileExtension != nullptr ? fileExtension : ".json")) {}

AgentBakeOutput JsonParamBakePipeline::Bake(const AgentBakeInput& input) {
    AgentBakeOutput out{};
    const auto t0 = std::chrono::steady_clock::now();
    AgentEnsureDirectory(input.outputDirectory.CStr());

    Utf8String payload = input.llmContent;
    if (!LooksLikeJsonObject(payload)) {
        payload = DefaultJsonFor(modality);
    }

    Utf8String path = input.outputDirectory;
    path.AppendUtf8("/params");
    path.AppendUtf8(extension.CStr());
    FILE* f = std::fopen(path.CStr(), "wb");
    if (f == nullptr) {
        out.errorMessage = Utf8String("JsonParamBakePipeline: cannot write params file");
        return out;
    }
    std::fwrite(payload.CStr(), 1, payload.ByteLength(), f);
    std::fclose(f);

    const auto t1 = std::chrono::steady_clock::now();
    out.bakeLatencyMs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
    out.ok = true;
    out.primaryAssetPath = path;
    return out;
}

}  // namespace Afire
