#include <gtest/gtest.h>

#include "afire/agent/AfireAgent.hpp"
#include "afire/agent/providers/PassthroughLlmProvider.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <filesystem>

namespace {

[[nodiscard]] std::string MakeTempRoot() {
    const auto root = std::filesystem::temp_directory_path() / "afire_agent_jobs";
    std::filesystem::create_directories(root);
    return root.string();
}

[[nodiscard]] Afire::UniquePtr<Afire::IAgentLlmProvider> MakePassthrough() {
    auto concrete = Afire::MakeUnique<Afire::PassthroughLlmProvider>();
    return Afire::UniquePtr<Afire::IAgentLlmProvider>(
            static_cast<Afire::IAgentLlmProvider*>(concrete.Release()));
}

}  // namespace

TEST(AfireAgentJobTest, MeshJobBakesPreviewGlb) {
    Afire::AfireAgent agent{};
    agent.SetLlmProvider(MakePassthrough());
    const std::string root = MakeTempRoot();
    agent.SetGeneratedRoot(Afire::Utf8String(root.c_str()));

    Afire::AgentJobSubmitRequest req{};
    req.modality = Afire::AgentModality::Mesh;
    req.prompt = Afire::Utf8String("wooden crate");
    const Afire::Utf8String jobId = agent.Submit(req);
    agent.Pump();

    const Afire::AgentJob* job = agent.FindJob(jobId.CStr());
    ASSERT_NE(job, nullptr);
    ASSERT_EQ(job->state, Afire::AgentJobState::PreviewReady) << job->errorMessage.CStr();
    EXPECT_TRUE(std::filesystem::exists(job->previewAssetPath.CStr()));
    EXPECT_TRUE(std::filesystem::exists(job->provenancePath.CStr()));
    EXPECT_TRUE(agent.Accept(jobId.CStr()));
    EXPECT_EQ(agent.FindJob(jobId.CStr())->state, Afire::AgentJobState::Accepted);

    Afire::GameWorld world{};
    auto load = world.Assets().TryLoadGltf(job->previewAssetPath.CStr());
    EXPECT_TRUE(load.ok) << load.errorMessage.CStr();
    std::filesystem::remove_all(root);
}

TEST(AfireAgentJobTest, TextureAndSceneModalitiesBakeJson) {
    Afire::AfireAgent agent{};
    agent.SetLlmProvider(MakePassthrough());
    const std::string root = MakeTempRoot();
    agent.SetGeneratedRoot(Afire::Utf8String(root.c_str()));

    Afire::AgentJobSubmitRequest tex{};
    tex.modality = Afire::AgentModality::Texture;
    tex.prompt = Afire::Utf8String("checker floor");
    const Afire::Utf8String texId = agent.Submit(tex);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(texId.CStr())->state, Afire::AgentJobState::PreviewReady);

    Afire::AgentJobSubmitRequest scene{};
    scene.modality = Afire::AgentModality::Scene;
    scene.prompt = Afire::Utf8String("spawn crate");
    const Afire::Utf8String sceneId = agent.Submit(scene);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(sceneId.CStr())->state, Afire::AgentJobState::PreviewReady);

    Afire::AgentJobSubmitRequest sprite{};
    sprite.modality = Afire::AgentModality::Sprite;
    sprite.prompt = Afire::Utf8String("hero idle");
    const Afire::Utf8String spriteId = agent.Submit(sprite);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(spriteId.CStr())->state, Afire::AgentJobState::PreviewReady);

    Afire::AgentJobSubmitRequest anim{};
    anim.modality = Afire::AgentModality::Animation;
    anim.prompt = Afire::Utf8String("walk cycle");
    const Afire::Utf8String animId = agent.Submit(anim);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(animId.CStr())->state, Afire::AgentJobState::PreviewReady);

    EXPECT_GE(agent.GetJobsCompleted(), 4u);
    std::filesystem::remove_all(root);
}

TEST(AfireAgentJobTest, CancelQueuedJob) {
    Afire::AfireAgent agent{};
    agent.SetLlmProvider(MakePassthrough());
    Afire::AgentJobSubmitRequest req{};
    req.modality = Afire::AgentModality::Mesh;
    req.prompt = Afire::Utf8String("cancel me");
    const Afire::Utf8String jobId = agent.Submit(req);
    agent.RequestCancel(jobId.CStr());
    agent.Pump();
    ASSERT_EQ(agent.FindJob(jobId.CStr())->state, Afire::AgentJobState::Cancelled);
    EXPECT_GE(agent.GetJobsCancelled(), 1u);
}

TEST(AfireAgentJobTest, RejectPreview) {
    Afire::AfireAgent agent{};
    agent.SetLlmProvider(MakePassthrough());
    const std::string root = MakeTempRoot();
    agent.SetGeneratedRoot(Afire::Utf8String(root.c_str()));
    Afire::AgentJobSubmitRequest req{};
    req.modality = Afire::AgentModality::Material;
    req.prompt = Afire::Utf8String("metal");
    const Afire::Utf8String jobId = agent.Submit(req);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(jobId.CStr())->state, Afire::AgentJobState::PreviewReady);
    EXPECT_TRUE(agent.Reject(jobId.CStr()));
    EXPECT_EQ(agent.FindJob(jobId.CStr())->state, Afire::AgentJobState::Rejected);
    std::filesystem::remove_all(root);
}

TEST(AfireAgentJobTest, PromptCacheHitsOnRepeat) {
    Afire::AfireAgent agent{};
    agent.SetLlmProvider(MakePassthrough());
    const std::string root = MakeTempRoot();
    agent.SetGeneratedRoot(Afire::Utf8String(root.c_str()));

    Afire::AgentJobSubmitRequest req{};
    req.modality = Afire::AgentModality::Vfx;
    req.prompt = Afire::Utf8String("same spark");
    const Afire::Utf8String a = agent.Submit(req);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(a.CStr())->state, Afire::AgentJobState::PreviewReady);

    const Afire::Utf8String b = agent.Submit(req);
    agent.Pump();
    ASSERT_EQ(agent.FindJob(b.CStr())->state, Afire::AgentJobState::PreviewReady);
    EXPECT_GE(agent.GetCacheHits(), 1u);
    std::filesystem::remove_all(root);
}
