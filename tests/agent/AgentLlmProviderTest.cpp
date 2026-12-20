#include <gtest/gtest.h>

#include <cstring>

#include "afire/agent/providers/AgentHttpClient.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/agent/providers/HttpCloudLlmProvider.hpp"
#include "afire/agent/providers/LlmProviderFactory.hpp"
#include "afire/agent/providers/LocalLlamaCppProvider.hpp"
#include "afire/agent/providers/PassthroughLlmProvider.hpp"
#include "afire/forge/ForgeLang.hpp"
#include "afire/forge/providers/HttpCloudForgeProvider.hpp"
#include "afire/forge/providers/LocalLlmForgeProvider.hpp"

TEST(AgentHttpClientTest, RejectsHttpsExplicitly) {
    Afire::AgentHttpResponse r =
            Afire::AgentHttpClient::PostJson("https://example.com", "/v1/chat/completions", "{}", nullptr);
    EXPECT_FALSE(r.ok);
    EXPECT_NE(std::strstr(r.errorMessage.CStr(), "HTTPS"), nullptr);
}

TEST(AgentHttpExtractTest, ParsesOpenAiStyleContent) {
    Afire::Utf8String body(
            "{\"choices\":[{\"message\":{\"content\":\"box = box(1,1,1)\\nexport(box, \\\"x\\\")\\n\"}}]}");
    Afire::Utf8String content;
    ASSERT_TRUE(Afire::AgentHttpExtractChatContent(body, content));
    EXPECT_NE(std::strstr(content.CStr(), "export("), nullptr);
}

TEST(PassthroughLlmProviderTest, EmitsCompilableForgeLang) {
    Afire::PassthroughLlmProvider provider{};
    Afire::AgentLlmChatRequest req{};
    req.userPrompt = Afire::Utf8String("make a crate");
    Afire::AgentLlmChatResult out = provider.CompleteChat(req);
    ASSERT_TRUE(out.ok);
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(out.content.CStr());
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty()
                                         ? ""
                                         : compiled.diagnostics.items[0].message.CStr());
}

TEST(PassthroughLlmProviderTest, EmitsJsonForPrefixedPrompt) {
    Afire::PassthroughLlmProvider provider{};
    Afire::AgentLlmChatRequest req{};
    req.userPrompt = Afire::Utf8String("JSON:texture please");
    Afire::AgentLlmChatResult out = provider.CompleteChat(req);
    ASSERT_TRUE(out.ok);
    EXPECT_EQ(out.content.CStr()[0], '{');
}

TEST(LlmProviderFactoryTest, DefaultKindIsLocal) {
    Afire::AgentLlmConfig cfg{};
    EXPECT_EQ(cfg.kind, Afire::AgentLlmKind::Local);
    EXPECT_STREQ(cfg.localBaseUrl.CStr(), "http://localhost:9931");
    Afire::UniquePtr<Afire::IAgentLlmProvider> local = Afire::LlmProviderFactory::Create(cfg);
    ASSERT_NE(local.Get(), nullptr);
    EXPECT_STREQ(local->GetProviderName(), "LocalLlamaCpp");
}

TEST(LlmProviderFactoryTest, CreatesPassthroughAndCloud) {
    Afire::AgentLlmConfig pass{};
    pass.kind = Afire::AgentLlmKind::Passthrough;
    Afire::UniquePtr<Afire::IAgentLlmProvider> p = Afire::LlmProviderFactory::Create(pass);
    ASSERT_NE(p.Get(), nullptr);
    EXPECT_STREQ(p->GetProviderName(), "Passthrough");

    Afire::AgentLlmConfig cloud{};
    cloud.kind = Afire::AgentLlmKind::Cloud;
    cloud.cloudEndpoint = Afire::Utf8String("http://127.0.0.1:9/v1/chat/completions");
    cloud.cloudApiKey = Afire::Utf8String("test-key");
    Afire::UniquePtr<Afire::IAgentLlmProvider> c = Afire::LlmProviderFactory::Create(cloud);
    ASSERT_NE(c.Get(), nullptr);
    EXPECT_STREQ(c->GetProviderName(), "HttpCloud");
}

TEST(HttpCloudLlmProviderTest, RequiresEndpointAndKey) {
    Afire::HttpCloudLlmProvider provider(Afire::Utf8String(""), Afire::Utf8String(""), Afire::Utf8String("m"));
    Afire::AgentLlmChatRequest req{};
    req.userPrompt = Afire::Utf8String("hi");
    Afire::AgentLlmChatResult out = provider.CompleteChat(req);
    EXPECT_FALSE(out.ok);
}

TEST(LocalLlamaCppProviderTest, ConnectFailureIsExplicit) {
    Afire::LocalLlamaCppProvider provider(Afire::Utf8String("http://127.0.0.1:1"), Afire::Utf8String("local"));
    Afire::AgentLlmChatRequest req{};
    req.userPrompt = Afire::Utf8String("hi");
    Afire::AgentLlmChatResult out = provider.CompleteChat(req);
    EXPECT_FALSE(out.ok);
    EXPECT_FALSE(out.errorMessage.IsEmpty());
}

TEST(ForgeHttpCloudAdapterTest, OfflineFallbackStillSkinned) {
    Afire::HttpCloudForgeProvider provider{};
    Afire::ForgePrompt prompt{};
    prompt.text = Afire::Utf8String("make a character");
    Afire::ForgePromptResult out = provider.Request(prompt);
    ASSERT_TRUE(out.ok);
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(out.forgeScript.CStr());
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty()
                                         ? ""
                                         : compiled.diagnostics.items[0].message.CStr());
    EXPECT_EQ(compiled.scene.exportKind, Afire::ForgeExportKind::Skinned);
}

TEST(ForgeLocalLlmAdapterTest, InstantiatesWithoutCrash) {
    Afire::LocalLlmForgeProvider provider{};
    Afire::ForgePrompt prompt{};
    prompt.text = Afire::Utf8String("crate");
    // Without a local llama.cpp server this returns an error — must not crash.
    Afire::ForgePromptResult out = provider.Request(prompt);
    (void)out;
}
