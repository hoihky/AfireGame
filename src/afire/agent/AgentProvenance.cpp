#include "afire/agent/AgentProvenance.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

#if defined(_WIN32)
#include <direct.h>
#endif

namespace Afire {
namespace {

[[nodiscard]] const char* ModalityName(const AgentModality m) {
    switch (m) {
        case AgentModality::Mesh:
            return "mesh";
        case AgentModality::Texture:
            return "texture";
        case AgentModality::Material:
            return "material";
        case AgentModality::Vfx:
            return "vfx";
        case AgentModality::Audio:
            return "audio";
        case AgentModality::WorldParams:
            return "world_params";
        case AgentModality::Scene:
            return "scene";
        case AgentModality::Tilemap:
            return "tilemap";
        case AgentModality::Prefab:
            return "prefab";
        case AgentModality::Sprite:
            return "sprite";
        case AgentModality::Animation:
            return "animation";
        case AgentModality::EnvironmentVolume:
            return "environment_volume";
        default:
            return "unknown";
    }
}

[[nodiscard]] bool MkDirOne(const char* path) {
#if defined(_WIN32)
    return _mkdir(path) == 0 || errno == EEXIST;
#else
    return ::mkdir(path, 0755) == 0 || errno == EEXIST;
#endif
}

}  // namespace

bool AgentEnsureDirectory(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    char buf[512];
    const std::size_t len = std::strlen(path);
    if (len >= sizeof(buf)) {
        return false;
    }
    std::memcpy(buf, path, len + 1);
    for (std::size_t i = 1; i < len; ++i) {
        if (buf[i] != '/' && buf[i] != '\\') {
            continue;
        }
        const char saved = buf[i];
        buf[i] = '\0';
        if (!MkDirOne(buf)) {
            return false;
        }
        buf[i] = saved;
    }
    return MkDirOne(buf);
}

bool AgentWriteProvenanceFile(
        const char* path,
        const AgentJob& job,
        const char* providerName,
        const char* primaryAssetPath) {
    if (path == nullptr) {
        return false;
    }
    FILE* f = std::fopen(path, "wb");
    if (f == nullptr) {
        return false;
    }
    std::fprintf(f, "{\n");
    std::fprintf(f, "  \"format\": \"afire_gen_v1\",\n");
    std::fprintf(f, "  \"jobId\": \"%s\",\n", job.id.CStr());
    std::fprintf(f, "  \"modality\": \"%s\",\n", ModalityName(job.modality));
    std::fprintf(f, "  \"provider\": \"%s\",\n", providerName != nullptr ? providerName : "");
    std::fprintf(f, "  \"asset\": \"%s\",\n", primaryAssetPath != nullptr ? primaryAssetPath : "");
    std::fprintf(f,
                 "  \"timingMs\": {\"llm\": %llu, \"bake\": %llu, \"total\": %llu}\n",
                 static_cast<unsigned long long>(job.timing.llmMs),
                 static_cast<unsigned long long>(job.timing.bakeMs),
                 static_cast<unsigned long long>(job.timing.totalMs));
    std::fprintf(f, "}\n");
    std::fclose(f);
    return true;
}

}  // namespace Afire
