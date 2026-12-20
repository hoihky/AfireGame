#pragma once

#include "afire/agent/AgentJob.hpp"
#include "afire/agent/bake/IAssetBakePipeline.hpp"
#include "afire/agent/providers/IAgentLlmProvider.hpp"
#include "afire/agent/providers/LlmProviderFactory.hpp"
#include "afire/core/Array.hpp"
#include "afire/core/UniquePtr.hpp"

namespace Afire {

/**
 * Built-in asset agent: enqueue jobs, call LLM (out-of-process), bake via modality pipelines.
 * Feature-flag friendly; games never require this type.
 */
class AfireAgent {
public:
    static constexpr std::size_t DefaultMaxConcurrentJobs = 1;
    static constexpr int DefaultMaxRepairAttempts = 2;

    AfireAgent();

    void SetLlmProvider(UniquePtr<IAgentLlmProvider> provider) noexcept;
    void SetConfig(AgentLlmConfig config) noexcept;
    void ConfigureFromEnvironment();

    void RegisterPipeline(UniquePtr<IAssetBakePipeline> pipeline);
    void SetGeneratedRoot(Utf8String root) noexcept;
    void SetMaxConcurrentJobs(std::size_t maxJobs) noexcept;

    [[nodiscard]] Utf8String Submit(const AgentJobSubmitRequest& request);
    void RequestCancel(const char* jobId);
    [[nodiscard]] bool Accept(const char* jobId);
    [[nodiscard]] bool Reject(const char* jobId);

    /** Process at most one heavy job per call (bounded memory / latency). */
    void Pump();

    [[nodiscard]] const AgentJob* FindJob(const char* jobId) const noexcept;
    [[nodiscard]] const Array<AgentJob>& GetJobs() const noexcept { return jobs; }

    [[nodiscard]] IAgentLlmProvider* GetLlmProvider() noexcept { return llm.Get(); }
    [[nodiscard]] std::uint64_t GetCacheHits() const noexcept { return cacheHits; }
    [[nodiscard]] std::uint64_t GetJobsCompleted() const noexcept { return jobsCompleted; }
    [[nodiscard]] std::uint64_t GetJobsFailed() const noexcept { return jobsFailed; }
    [[nodiscard]] std::uint64_t GetJobsCancelled() const noexcept { return jobsCancelled; }
    void ClearPromptCache() noexcept;

private:
    struct PromptCacheEntry {
        Utf8String key;
        Utf8String assetPath;
    };

    [[nodiscard]] IAssetBakePipeline* FindPipeline(AgentModality modality) noexcept;
    void RunJob(AgentJob& job);
    [[nodiscard]] Utf8String MakeJobId() const;
    [[nodiscard]] Utf8String SystemPromptFor(AgentModality modality) const;
    [[nodiscard]] Utf8String MakeCacheKey(const AgentJob& job) const;
    [[nodiscard]] const PromptCacheEntry* FindCacheEntry(const Utf8String& key) const noexcept;
    void RememberCache(Utf8String key, Utf8String assetPath);

    UniquePtr<IAgentLlmProvider> llm;
    AgentLlmConfig config{};
    Array<UniquePtr<IAssetBakePipeline>> pipelines;
    Array<AgentJob> jobs;
    Array<PromptCacheEntry> promptCache;
    Utf8String generatedRoot{Utf8String("assets/generated")};
    std::size_t maxConcurrent = DefaultMaxConcurrentJobs;
    std::uint64_t nextJobSerial = 1;
    std::uint64_t cacheHits = 0;
    std::uint64_t jobsCompleted = 0;
    std::uint64_t jobsFailed = 0;
    std::uint64_t jobsCancelled = 0;
    std::size_t activeHeavyJobs = 0;
    static constexpr std::size_t MaxPromptCacheEntries = 32;
};

}  // namespace Afire
