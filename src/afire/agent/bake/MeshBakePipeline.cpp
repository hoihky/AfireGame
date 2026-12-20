#include "afire/agent/bake/MeshBakePipeline.hpp"

#include "afire/agent/AgentProvenance.hpp"
#include "afire/forge/ForgeLang.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

namespace Afire {
namespace {

[[nodiscard]] Utf8String StripMarkdownFences(const Utf8String& in) {
    const char* s = in.CStr();
    if (std::strncmp(s, "```", 3) != 0) {
        return in;
    }
    const char* start = std::strchr(s, '\n');
    if (start == nullptr) {
        return in;
    }
    ++start;
    const char* end = std::strstr(start, "```");
    if (end == nullptr) {
        return Utf8String(start);
    }
    std::string body(start, static_cast<std::size_t>(end - start));
    return Utf8String(body.c_str());
}

[[nodiscard]] bool LooksLikeForgeLang(const Utf8String& script) {
    return std::strstr(script.CStr(), "export(") != nullptr ||
           std::strstr(script.CStr(), "export_skinned(") != nullptr;
}

}  // namespace

AgentBakeOutput MeshBakePipeline::Bake(const AgentBakeInput& input) {
    AgentBakeOutput out{};
    const auto t0 = std::chrono::steady_clock::now();
    Utf8String script = StripMarkdownFences(input.llmContent);
    if (!LooksLikeForgeLang(script)) {
        out.errorMessage = Utf8String("MeshBakePipeline: LLM content is not ForgeLang (missing export)");
        return out;
    }
    AgentEnsureDirectory(input.outputDirectory.CStr());
    Utf8String glbPath = input.outputDirectory;
    glbPath.AppendUtf8("/mesh.glb");
    const ForgeCompileResult compiled = ForgeCompileToGlb(script.CStr(), glbPath.CStr());
    const auto t1 = std::chrono::steady_clock::now();
    out.bakeLatencyMs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
    if (!compiled.ok) {
        out.errorMessage = compiled.diagnostics.items.IsEmpty()
                                   ? Utf8String("ForgeCompileToGlb failed")
                                   : compiled.diagnostics.items[0].message;
        return out;
    }
    out.ok = true;
    out.primaryAssetPath = glbPath;
    return out;
}

}  // namespace Afire
