#include <gtest/gtest.h>

#include <cstring>

#include "afire/agent/ImageGenAdapter.hpp"
#include "afire/agent/bake/JsonParamBakePipeline.hpp"
#include "afire/agent/bake/MeshBakePipeline.hpp"
#include "afire/agent/providers/PassthroughLlmProvider.hpp"

#include <cstdio>
#include <filesystem>

namespace {

[[nodiscard]] std::string MakeTempDir(const char* tag) {
    const auto root = std::filesystem::temp_directory_path() / tag;
    std::filesystem::create_directories(root);
    return root.string();
}

}  // namespace

TEST(MeshBakePipelineTest, CompilesPassthroughForgeToGlb) {
    Afire::PassthroughLlmProvider llm{};
    Afire::AgentLlmChatRequest req{};
    req.userPrompt = Afire::Utf8String("crate");
    Afire::AgentLlmChatResult chat = llm.CompleteChat(req);
    ASSERT_TRUE(chat.ok);

    const std::string dir = MakeTempDir("afire_agent_mesh_bake");
    Afire::MeshBakePipeline pipeline{};
    Afire::AgentBakeInput in{};
    in.modality = Afire::AgentModality::Mesh;
    in.jobId = Afire::Utf8String("job_mesh");
    in.prompt = Afire::Utf8String("crate");
    in.llmContent = chat.content;
    in.outputDirectory = Afire::Utf8String(dir.c_str());
    Afire::AgentBakeOutput out = pipeline.Bake(in);
    ASSERT_TRUE(out.ok) << out.errorMessage.CStr();
    EXPECT_NE(std::strstr(out.primaryAssetPath.CStr(), "mesh.glb"), nullptr);
    EXPECT_TRUE(std::filesystem::exists(out.primaryAssetPath.CStr()));
    std::filesystem::remove_all(dir);
}

TEST(MeshBakePipelineTest, RejectsNonForgeContent) {
    Afire::MeshBakePipeline pipeline{};
    Afire::AgentBakeInput in{};
    in.llmContent = Afire::Utf8String("not forge");
    in.outputDirectory = Afire::Utf8String(".");
    Afire::AgentBakeOutput out = pipeline.Bake(in);
    EXPECT_FALSE(out.ok);
}

TEST(JsonParamBakePipelineTest, WritesAllCoreModalities) {
    const Afire::AgentModality modalities[] = {
            Afire::AgentModality::Texture,   Afire::AgentModality::Material, Afire::AgentModality::Vfx,
            Afire::AgentModality::Audio,     Afire::AgentModality::WorldParams,
            Afire::AgentModality::Scene,     Afire::AgentModality::Tilemap,  Afire::AgentModality::Prefab,
            Afire::AgentModality::Sprite,    Afire::AgentModality::Animation,
            Afire::AgentModality::EnvironmentVolume,
    };
    for (const Afire::AgentModality m : modalities) {
        const std::string dir = MakeTempDir("afire_agent_json_bake");
        Afire::JsonParamBakePipeline pipeline(m, ".json");
        EXPECT_EQ(pipeline.GetModality(), m);
        Afire::AgentBakeInput in{};
        in.modality = m;
        in.jobId = Afire::Utf8String("job_json");
        in.llmContent = Afire::Utf8String("not-json");
        in.outputDirectory = Afire::Utf8String(dir.c_str());
        Afire::AgentBakeOutput out = pipeline.Bake(in);
        ASSERT_TRUE(out.ok) << static_cast<int>(m);
        EXPECT_TRUE(std::filesystem::exists(out.primaryAssetPath.CStr()));
        std::filesystem::remove_all(dir);
    }
}

TEST(JsonParamBakePipelineTest, PreservesValidJsonPayload) {
    const std::string dir = MakeTempDir("afire_agent_json_keep");
    Afire::JsonParamBakePipeline pipeline(Afire::AgentModality::Vfx, ".afirevfx.json");
    Afire::AgentBakeInput in{};
    in.modality = Afire::AgentModality::Vfx;
    in.llmContent = Afire::Utf8String("{\"emitters\":[{\"rate\":5}]}");
    in.outputDirectory = Afire::Utf8String(dir.c_str());
    Afire::AgentBakeOutput out = pipeline.Bake(in);
    ASSERT_TRUE(out.ok);
    FILE* f = std::fopen(out.primaryAssetPath.CStr(), "rb");
    ASSERT_NE(f, nullptr);
    char buf[128]{};
    const std::size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
    std::fclose(f);
    buf[n] = '\0';
    EXPECT_NE(std::strstr(buf, "\"rate\":5"), nullptr);
    std::filesystem::remove_all(dir);
}

TEST(ImageGenAdapterTest, NullAdapterUnavailable) {
    Afire::NullImageGenAdapter adapter{};
    EXPECT_FALSE(adapter.IsAvailable());
    EXPECT_FALSE(adapter.GenerateToFile(Afire::Utf8String("tex"), Afire::Utf8String("out.png")));
}
