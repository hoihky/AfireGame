#include "afire/agent/AfireAgent.hpp"

#include "afire/agent/AgentProvenance.hpp"
#include "afire/agent/bake/JsonParamBakePipeline.hpp"
#include "afire/agent/bake/MeshBakePipeline.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace Afire {
namespace {

// Embedded compact system card (mirrors docs/forge/ai-system-prompt.md) — keep short for latency.
constexpr const char* kForgeSystemPrompt =
        "You generate ForgeLang only for AfireForge. End with export(...) or export_skinned(...). "
        "Primitives: box,cyl,sphere,capsule,cone,prism. No markdown fences.";

[[nodiscard]] const char* ModalityFolder(const AgentModality m) {
    switch (m) {
        case AgentModality::Mesh:
            return "meshes";
        case AgentModality::Texture:
            return "textures";
        case AgentModality::Material:
            return "materials";
        case AgentModality::Vfx:
            return "vfx";
        case AgentModality::Audio:
            return "audio";
        case AgentModality::WorldParams:
            return "world";
        case AgentModality::Scene:
            return "scenes";
        case AgentModality::Tilemap:
            return "tilemaps";
        case AgentModality::Prefab:
            return "prefabs";
        case AgentModality::Sprite:
            return "sprites";
        case AgentModality::Animation:
            return "animation";
        case AgentModality::EnvironmentVolume:
            return "volumes";
        default:
            return "misc";
    }
}

template<typename TPipeline, typename... Args>
void RegisterPipelineTyped(AfireAgent& agent, Args&&... args) {
    auto concrete = MakeUnique<TPipeline>(Forward<Args>(args)...);
    agent.RegisterPipeline(UniquePtr<IAssetBakePipeline>(static_cast<IAssetBakePipeline*>(concrete.Release())));
}

}  // namespace

AfireAgent::AfireAgent() {
    RegisterPipelineTyped<MeshBakePipeline>(*this);
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Texture, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Material, ".afiremat.json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Vfx, ".afirevfx.json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Audio, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::WorldParams, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Scene, ".afirescene.ops.json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Tilemap, ".afiremap.json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Prefab, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Sprite, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::Animation, ".json");
    RegisterPipelineTyped<JsonParamBakePipeline>(*this, AgentModality::EnvironmentVolume, ".json");
    ConfigureFromEnvironment();
}

void AfireAgent::SetLlmProvider(UniquePtr<IAgentLlmProvider> provider) noexcept {
    llm = MoveTemp(provider);
}

void AfireAgent::SetConfig(AgentLlmConfig cfg) noexcept {
    config = MoveTemp(cfg);
}

void AfireAgent::ConfigureFromEnvironment() {
    config = LlmProviderFactory::FromEnvironment();
    llm = LlmProviderFactory::Create(config);
}

void AfireAgent::RegisterPipeline(UniquePtr<IAssetBakePipeline> pipeline) {
    if (pipeline) {
        pipelines.PushBack(MoveTemp(pipeline));
    }
}

void AfireAgent::SetGeneratedRoot(Utf8String root) noexcept {
    generatedRoot = MoveTemp(root);
}

void AfireAgent::SetMaxConcurrentJobs(const std::size_t maxJobs) noexcept {
    maxConcurrent = maxJobs == 0 ? 1 : maxJobs;
}

Utf8String AfireAgent::MakeJobId() const {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "job_%llu", static_cast<unsigned long long>(nextJobSerial));
    return Utf8String(buf);
}

Utf8String AfireAgent::SystemPromptFor(const AgentModality modality) const {
    if (modality == AgentModality::Mesh) {
        return Utf8String(kForgeSystemPrompt);
    }
    return Utf8String(
            "Reply with a single JSON object only (no markdown) matching the requested game asset schema.");
}

void AfireAgent::ClearPromptCache() noexcept {
    promptCache.Clear();
}

Utf8String AfireAgent::MakeCacheKey(const AgentJob& job) const {
    char prefix[16];
    std::snprintf(prefix, sizeof(prefix), "m%u:", static_cast<unsigned>(job.modality));
    Utf8String key(prefix);
    key.AppendUtf8(job.prompt);
    return key;
}

const AfireAgent::PromptCacheEntry* AfireAgent::FindCacheEntry(const Utf8String& key) const noexcept {
    for (std::size_t i = 0; i < promptCache.GetSize(); ++i) {
        if (std::strcmp(promptCache[i].key.CStr(), key.CStr()) == 0) {
            return &promptCache[i];
        }
    }
    return nullptr;
}

void AfireAgent::RememberCache(Utf8String key, Utf8String assetPath) {
    if (promptCache.GetSize() >= MaxPromptCacheEntries) {
        promptCache.RemoveAt(0);
    }
    PromptCacheEntry entry{};
    entry.key = MoveTemp(key);
    entry.assetPath = MoveTemp(assetPath);
    promptCache.PushBack(MoveTemp(entry));
}

IAssetBakePipeline* AfireAgent::FindPipeline(const AgentModality modality) noexcept {
    for (std::size_t i = 0; i < pipelines.GetSize(); ++i) {
        if (pipelines[i] && pipelines[i]->GetModality() == modality) {
            return pipelines[i].Get();
        }
    }
    return nullptr;
}

Utf8String AfireAgent::Submit(const AgentJobSubmitRequest& request) {
    AgentJob job{};
    job.id = MakeJobId();
    ++nextJobSerial;
    job.modality = request.modality;
    job.prompt = request.prompt;
    job.state = AgentJobState::Queued;
    jobs.PushBack(MoveTemp(job));
    return jobs[jobs.GetSize() - 1].id;
}

void AfireAgent::RequestCancel(const char* jobId) {
    AgentJob* job = const_cast<AgentJob*>(FindJob(jobId));
    if (job != nullptr) {
        job->cancelRequested = true;
        if (job->state == AgentJobState::Queued) {
            job->state = AgentJobState::Cancelled;
            ++jobsCancelled;
        }
    }
}

bool AfireAgent::Accept(const char* jobId) {
    AgentJob* job = const_cast<AgentJob*>(FindJob(jobId));
    if (job == nullptr || job->state != AgentJobState::PreviewReady) {
        return false;
    }
    job->state = AgentJobState::Accepted;
    return true;
}

bool AfireAgent::Reject(const char* jobId) {
    AgentJob* job = const_cast<AgentJob*>(FindJob(jobId));
    if (job == nullptr) {
        return false;
    }
    if (job->state == AgentJobState::PreviewReady || job->state == AgentJobState::Running ||
        job->state == AgentJobState::Queued) {
        job->state = AgentJobState::Rejected;
        job->cancelRequested = true;
        return true;
    }
    return false;
}

const AgentJob* AfireAgent::FindJob(const char* jobId) const noexcept {
    if (jobId == nullptr) {
        return nullptr;
    }
    for (std::size_t i = 0; i < jobs.GetSize(); ++i) {
        if (std::strcmp(jobs[i].id.CStr(), jobId) == 0) {
            return &jobs[i];
        }
    }
    return nullptr;
}

void AfireAgent::RunJob(AgentJob& job) {
    const auto totalStart = std::chrono::steady_clock::now();
    if (job.cancelRequested) {
        job.state = AgentJobState::Cancelled;
        ++jobsCancelled;
        return;
    }
    job.state = AgentJobState::Running;

    const Utf8String cacheKey = MakeCacheKey(job);
    if (const PromptCacheEntry* hit = FindCacheEntry(cacheKey)) {
        job.previewAssetPath = hit->assetPath;
        job.state = AgentJobState::PreviewReady;
        ++cacheHits;
        ++jobsCompleted;
        const auto totalEnd = std::chrono::steady_clock::now();
        job.timing.totalMs = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart).count());
        return;
    }

    if (!llm) {
        job.state = AgentJobState::Failed;
        job.errorMessage = Utf8String("No LLM provider configured");
        ++jobsFailed;
        return;
    }

    IAssetBakePipeline* pipeline = FindPipeline(job.modality);
    if (pipeline == nullptr) {
        job.state = AgentJobState::Failed;
        job.errorMessage = Utf8String("No bake pipeline for modality");
        ++jobsFailed;
        return;
    }

    AgentLlmChatRequest chat{};
    chat.systemPrompt = SystemPromptFor(job.modality);
    chat.userPrompt = job.prompt;
    if (job.modality != AgentModality::Mesh) {
        Utf8String prefixed("JSON:");
        prefixed.AppendUtf8(job.prompt.CStr());
        chat.userPrompt = prefixed;
    }

    int attempts = 0;
    AgentLlmChatResult chatResult{};
    while (attempts <= DefaultMaxRepairAttempts) {
        if (job.cancelRequested) {
            job.state = AgentJobState::Cancelled;
            ++jobsCancelled;
            return;
        }
        chatResult = llm->CompleteChat(chat);
        job.timing.llmMs += chatResult.latencyMs;
        if (!chatResult.ok) {
            job.state = AgentJobState::Failed;
            job.errorMessage = chatResult.errorMessage;
            ++jobsFailed;
            return;
        }
        job.llmRaw = chatResult.content;

        Utf8String outDir = generatedRoot;
        (void)AgentEnsureDirectory(outDir.CStr());
        outDir.AppendUtf8("/");
        outDir.AppendUtf8(ModalityFolder(job.modality));
        (void)AgentEnsureDirectory(outDir.CStr());
        outDir.AppendUtf8("/");
        outDir.AppendUtf8(job.id.CStr());
        (void)AgentEnsureDirectory(outDir.CStr());

        AgentBakeInput bakeIn{};
        bakeIn.modality = job.modality;
        bakeIn.jobId = job.id;
        bakeIn.prompt = job.prompt;
        bakeIn.llmContent = job.llmRaw;
        bakeIn.outputDirectory = outDir;
        AgentBakeOutput bakeOut = pipeline->Bake(bakeIn);
        job.timing.bakeMs += bakeOut.bakeLatencyMs;
        if (bakeOut.ok) {
            job.previewAssetPath = bakeOut.primaryAssetPath;
            Utf8String prov = outDir;
            prov.AppendUtf8("/gen.afiregen.json");
            (void)AgentWriteProvenanceFile(
                    prov.CStr(), job, llm->GetProviderName(), bakeOut.primaryAssetPath.CStr());
            job.provenancePath = prov;
            job.state = AgentJobState::PreviewReady;
            RememberCache(cacheKey, job.previewAssetPath);
            ++jobsCompleted;
            const auto totalEnd = std::chrono::steady_clock::now();
            job.timing.totalMs = static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart).count());
            return;
        }
        // Repair loop: append diagnostics and retry
        Utf8String repair = job.prompt;
        repair.AppendUtf8("\nRepair previous output. Error: ");
        repair.AppendUtf8(bakeOut.errorMessage.CStr());
        chat.userPrompt = repair;
        ++attempts;
        job.errorMessage = bakeOut.errorMessage;
    }
    job.state = AgentJobState::Failed;
    ++jobsFailed;
    const auto totalEnd = std::chrono::steady_clock::now();
    job.timing.totalMs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart).count());
}

void AfireAgent::Pump() {
    if (activeHeavyJobs >= maxConcurrent) {
        return;
    }
    for (std::size_t i = 0; i < jobs.GetSize(); ++i) {
        if (jobs[i].state != AgentJobState::Queued) {
            continue;
        }
        ++activeHeavyJobs;
        RunJob(jobs[i]);
        if (activeHeavyJobs > 0) {
            --activeHeavyJobs;
        }
        break;  // one heavy job per Pump — low latency / memory
    }
}

}  // namespace Afire
