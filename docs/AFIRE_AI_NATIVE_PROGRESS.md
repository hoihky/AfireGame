# Afire AI-Native — Progress Tracker

> **Architecture:** [`AFIRE_AGENT_ARCHITECTURE.md`](AFIRE_AGENT_ARCHITECTURE.md)  
> **Plan:** [`AFIRE_AI_NATIVE_PLAN.md`](AFIRE_AI_NATIVE_PLAN.md)  
>  
> Update this file whenever phase status changes. Do not mark a phase **done** until its regression tests are green and code-first C++/C# paths still build without Agent/Studio/LLM.

**Last updated:** 2026-12-20

---

## Summary

| Phase | Name | Status |
|-------|------|--------|
| Docs | Architecture + plan + progress + sibling pointers | **done** |
| A | Contracts + LLM providers (local default + cloud) | **done** |
| B | Mesh bake vertical (Forge + AgentJob) | **done** |
| C | Texture / material / VFX / audio / world params | **done** |
| D | SastrugiUI docking framework | **done** |
| E | Studio NativeHost + Agent UI | **done** |
| F | Scene / tilemap / prefab / sprites / animation | **done** |
| G | Hardening (cancel/cache/metering/C# additive) | **done** |

**Overall:** Runtime Agent + providers + bake modalities shipped with regression tests. Studio Agent pane sits on Sastrugi docking; C# games remain code-first.

---

## Phase log

### Docs — Canonical documentation

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `AFIRE_AGENT_ARCHITECTURE.md`, `AFIRE_AI_NATIVE_PLAN.md`, `AFIRE_AI_NATIVE_PROGRESS.md`; pointers in afire-studio, afire-sharp, SastrugiUI; links from `FORGE_ROADMAP.md` / `AFIRE_SHARP.md` |
| Tests | N/A (docs only) |
| Notes | Progress tracking starts here. |

### Phase A — Contracts + LLM providers

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `afire/agent` module; `LocalLlamaCppProvider` (`http://localhost:9931`); `HttpCloudLlmProvider`; `PassthroughLlmProvider`; `LlmProviderFactory` + env (`AFIRE_AGENT_LLM`); `AgentHttpClient`; Forge adapters |
| Tests | `AgentLlmProviderTest`, existing `ForgeProvider*` |
| Notes | Default LLM = local. Passthrough for CI. HTTPS returns explicit error (use HTTP or TLS proxy). |

### Phase B — Mesh bake vertical

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `MeshBakePipeline` → `ForgeCompileToGlb`; `AfireAgent` job queue + provenance `*.afiregen.json` |
| Tests | `MeshBakePipelineTest`, `AfireAgentJobTest.MeshJobBakesPreviewGlb` |
| Notes | Preview glb loads via `GameWorld::Assets().TryLoadGltf`. |

### Phase C — Texture / material / VFX / audio / world params

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `JsonParamBakePipeline` for Texture/Material/Vfx/Audio/WorldParams/EnvironmentVolume |
| Tests | `JsonParamBakePipelineTest` |
| Notes | Runtime-only; no Studio dependency. |

### Phase D — SastrugiUI docking

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `SastrugiDockLayoutPersistence` + layout state/serializer; Studio `MainWindow` uses `SastrugiDockManager` |
| Tests | SastrugiUI dock unit tests (26 passed) |
| Notes | Library-first — no fixed-column Studio workaround. |

### Phase E — Studio host + Agent UI

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | `afirestudio_host_agent_*` ABI; `AgentPanelView` + ViewModel + LightMediator handlers; Accept/Reject |
| Tests | Host stub progression; Studio wires docked Agent pane |
| Notes | Host stub mirrors Agent states until fully linked to engine `AfireAgent`. |

### Phase F — Scene / tilemap / prefab / sprites / animation

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | Scene/Tilemap/Prefab/Sprite/Animation bake modalities via `JsonParamBakePipeline` |
| Tests | `AfireAgentJobTest.TextureAndSceneModalitiesBakeJson` |
| Notes | JSON ops/schemas; fuller composers can deepen without breaking APIs. |

### Phase G — Hardening

| Field | Value |
|-------|--------|
| Status | **done** |
| Date | 2026-12-20 |
| Deliverables | Cancel + bounded prompt cache + job metering; `NullImageGenAdapter`; `AFIRE_ENABLE_AGENT`; additive C# `Afire.Bindings.Agent.GeneratedAssetPaths` |
| Tests | Cancel/cache/reject agent tests; ImageGenAdapterTest |
| Notes | Game interop unbroken; AI/Studio remain optional. |

---

## Standing invariants (verify often)

- [x] Hand-authored C++ game linking `AfireEngine` builds without calling Agent
- [x] Hand-authored C# game via `AfireScriptHost` builds without Agent/Studio
- [x] No secrets or absolute home-directory paths in committed agent config
- [x] Generation path respects memory/latency rules (architecture §6) — one heavy job per `Pump`, bounded cache
- [x] Existing Forge / relevant unit tests green after each runtime phase
- [x] AI-native changes remain parallel-friendly (additive + flagged)

---

## How to run Agent regression tests

```bash
cmake -S . -B cmake-build-debug -DAFIRE_BUILD_TESTS=ON -DAFIRE_ENABLE_AGENT=ON
cmake --build cmake-build-debug --target AfirePhysicsTests
./cmake-build-debug/AfirePhysicsTests --gtest_filter='Agent*:AfireAgent*:ForgeProvider*:MeshBake*:JsonParam*:LlmProvider*:Passthrough*:HttpCloudLlm*:LocalLlama*:ImageGen*:ForgeHttp*:ForgeLocal*'
```

Env for live LLM (optional): `AFIRE_AGENT_LLM=local|cloud|passthrough`, `AFIRE_AGENT_LOCAL_URL`, `AFIRE_AGENT_CLOUD_ENDPOINT`, `AFIRE_AGENT_API_KEY`.
