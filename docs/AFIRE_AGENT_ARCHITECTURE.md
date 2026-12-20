# Afire Agent — Architecture (AI-native authoring)

> **Status:** Design locked for implementation. Progress: [`AFIRE_AI_NATIVE_PROGRESS.md`](AFIRE_AI_NATIVE_PROGRESS.md). Phased plan: [`AFIRE_AI_NATIVE_PLAN.md`](AFIRE_AI_NATIVE_PLAN.md).  
> **Related:** [`FORGE_ROADMAP.md`](FORGE_ROADMAP.md), [`forge/ai-system-prompt.md`](forge/ai-system-prompt.md), [`programming-guide/1-overview-architecture/15-afireforge.md`](programming-guide/1-overview-architecture/15-afireforge.md).

This document defines how Afire becomes an **AI-native game engine** while remaining a **code-first** runtime: AI Agent and Afire Studio accelerate authoring; they never replace or gate the public C++ / C# game APIs.

---

## 1. Product intent

Creators can type natural-language prompts (primarily in **Afire Studio**) to generate game-ready assets that land under the project asset tree and load at runtime like hand-authored content.

**Core loop:** Prompt → structured `AgentJob` → LLM proposes (ForgeLang / JSON) → **deterministic engine bake** → files + import → Accept/Reject → runtime uses assets **with LLM offline**.

---

## 2. Locked requirements

1. **Local LLM default** — llama.cpp server at `http://localhost:9931` (OpenAI-compatible chat). **Cloud HTTP provider** is fully implemented and selectable (`AFIRE_AGENT_LLM=local|cloud`, default `local`).
2. **Original OOP / SOLID code** — Strategy (providers), Factory (selection), Command (undo), Observer (job progress), Template Method (`IAssetBakePipeline`). No pasted Internet snippets.
3. **Regression tests** per provider and modality; existing Forge / scene / VFX / demos must stay green.
4. **Library-first** — if SastrugiUI lacks docking (etc.), build it in SastrugiUI before Studio workarounds.
5. **Flexible / extensible** — modality and provider plugins; shared editor services for AfireEditor and Studio.
6. **Runtime first** — engine generators and bake paths before Studio chrome.
7. **No breakages** — additive APIs; feature flags (`AFIRE_ENABLE_AGENT`, …).
8. **Low memory + low latency** — see §6.
9. **Optional AI / Studio** — hand-authored C++ / C# games remain first-class; no runtime dependency on Agent, Studio, or LLM.
10. **Documented plan + progress** — this file + plan + progress under `docs/`; siblings link here.
11. **Parallel with other runtime roadmaps** — AI-native work must proceed **alongside** (not instead of, and not blocking) other engine programs such as physics, 3D animation completeness, water/foliage, lighting, and editor milestones. Additive modules, feature flags, and narrow PRs keep tracks independent.

---

## 3. Code-first flexibility (mandatory)

Developers must be able to write entire games by calling public APIs only:

| Path | Entry |
|------|--------|
| C++ | Link `AfireEngine`, use ECS / `WorldAssets` / render submit APIs |
| C# | `Afire.Bindings` + `Afire.Scripting` loaded by `AfireScriptHost` |
| Templates | `afire-template` C++/C# samples |

```mermaid
flowchart LR
  Dev[Developer]
  Cpp[Cpp_links_AfireEngine]
  Cs[Csharp_via_AfireScriptHost]
  Engine[AfireEngine_runtime]
  Assets[Hand_or_DCC_assets]
  Dev --> Cpp
  Dev --> Cs
  Cpp --> Engine
  Cs --> Engine
  Assets --> Engine
```

- AI/Studio are **accelerators**, not required toolchain steps.
- Generated files are normal `assets/` keys — interchangeable with hand-made art.
- Game samples/templates must not require Agent or llama.cpp.

---

## 4. System context

```mermaid
flowchart LR
  User[Creator]
  Llama[llama.cpp_localhost_9931]
  Cloud[Cloud_LLM_API]

  subgraph studioRepo [afire-studio]
    StudioUI[AfireStudio_GUI]
    Host[AfireStudio.NativeHost]
  end

  subgraph sastrugiRepo [SastrugiUI]
    Dock[Docking_PropertyGrid_Palette]
  end

  subgraph engineRepo [afire_runtime]
    Agent[AfireAgent]
    Gen[BakePipelines]
    Assets[WorldAssets_Disk]
    EditorCpp[AfireEditor_reference]
    Runtime[AfireEngine_Play]
  end

  subgraph sharpRepo [afire-sharp]
    Bindings[Afire.Bindings]
    ScriptHost[AfireScriptHost_games]
  end

  User --> StudioUI
  User --> EditorCpp
  StudioUI --> Dock
  StudioUI --> Host
  Host --> Agent
  EditorCpp --> Agent
  Agent --> Llama
  Agent --> Cloud
  Agent --> Gen
  Gen --> Assets
  Assets --> Runtime
  Assets --> StudioUI
  Runtime --> ScriptHost
  ScriptHost --> Bindings
  Bindings --> Runtime
```

### Layer ownership

| Layer | Responsibility |
|-------|----------------|
| **AfireAgent (C++)** | Job queue, modality routing, validation, repair loop, provenance `*.afiregen.json` |
| **LLM providers** | `IAgentLlmProvider` — Local (default), Cloud, Passthrough (CI) |
| **Bake pipelines** | Forge mesh, texture, material, VFX, audio, tilemap, world params, prefab, scene, sprites/anim |
| **Import** | `GltfPrefabImporter`, `SceneSerializer`, catalog refresh |
| **afirestudio_host_*** | Editor/agent ABI only — **not** game `AfireInterop` |
| **Afire Studio** | Prompt UX, Accept/Reject, docked panels (after Sastrugi docking is solid) |
| **afire-sharp** | Runtime consumption of assets; additive APIs later; never gate games on Agent |

---

## 5. LLM providers (Strategy + Factory)

- **`LocalLlamaCppProvider` (DEFAULT):** base URL `http://localhost:9931`, `/v1/chat/completions`.
- **`HttpCloudLlmProvider`:** `AFIRE_AGENT_CLOUD_ENDPOINT`, `AFIRE_AGENT_API_KEY`, model id — never commit secrets.
- **`LlmProviderFactory`:** `AFIRE_AGENT_LLM=local|cloud` (default `local`).
- **Passthrough:** deterministic fixtures for CI without a live server.
- Forge `IForgePromptProvider` adapters reuse the same providers.

Model weights stay **out-of-process** (llama.cpp). The engine does not embed large models.

---

## 6. Performance (memory + latency)

**Goals:** bounded peak RAM during generation; low time-to-preview; no blocking of UI/render main thread.

**Rules:**

- Out-of-process LLM; single heavy job by default (small configurable queue).
- Stream/discard completions after parse; compact provenance only.
- Fail-fast validation before CSG/mesh/texture work; capped repair retries.
- Bake off main thread; main-thread `Pump` / `WorldAssets` register only.
- Cap triangles, texture size, VFX budgets; write to `assets/generated/` without duplicate residency.
- Purge scratch on Reject/cancel; lazy low-LOD preview when useful.
- Stage timing telemetry (LLM → validate → bake → import) for budgets/tests.

---

## 7. User interaction flow

```mermaid
sequenceDiagram
  actor User
  participant Studio as AfireStudio
  participant Host as NativeHost
  participant Agent as AfireAgent
  participant LLM as Local_or_Cloud
  participant Bake as BakePipeline
  participant Disk as assets_generated

  User->>Studio: Prompt_and_modality
  Studio->>Host: agent_submit
  Host->>Agent: Enqueue_job
  Agent->>LLM: Chat_system_card_schema
  LLM-->>Agent: ForgeLang_or_JSON
  Agent->>Agent: Validate_repair
  Agent->>Bake: Deterministic_bake
  Bake->>Disk: Asset_plus_afiregen
  Agent-->>Studio: Preview_ready
  User->>Studio: Accept_or_Reject
  Note over Disk: Runtime_loads_without_LLM
```

Studio and **AfireEditor** both call the **same** `AfireAgent` API. Games use only runtime asset APIs.

---

## 8. Generation domains

**v1+ art modalities:** mesh, texture, material, VFX, scene, sprites/atlases, 2D/3D animation, audio, tilemaps, world params (terrain/foliage/water/sky), prefabs, collision extras, LOD/variants, environment volumes.

**Later / separate tracks:** shader graphs, dialogue/quests, gameplay AI, HUD layout, navmesh-as-primary, multiplayer.

**Process:** style bible (bounded), Accept/Reject + undo, provenance/seeds, allowlists + prompt-injection hardening.

On-disk layout: `assets/generated/<modality>/<jobId>/` + `*.afiregen.json`.

---

## 9. Parallelism with other engine plans

AI-native is **one program among many**. Examples of peer tracks (non-exhaustive): physics system plans, 3D animation completeness, water/foliage roadmaps, scene/rendering gaps, Afire Editor milestones, C# bindings coverage.

**Rules so tracks stay parallel:**

- Own code under clear modules (`afire/agent/`, bake pipelines, Studio Agent UI) — avoid drive-by rewrites of unrelated subsystems.
- Prefer **additive** APIs and `AFIRE_ENABLE_AGENT` (and similar) flags; default-off until a slice is green.
- Do not require unrelated roadmaps to finish before Agent work (or vice versa), except for **explicit dependencies** (e.g. a modality that consumes a new animation clip API waits only on that API surface).
- CI/regression: Agent changes must not break demos/tests owned by other tracks; other tracks must not need Agent/LLM to build.
- Coordinate shared files (e.g. `WorldAssets`, serializers) with small, reviewable diffs and stable contracts.

See also peer docs: [`ANIMATION_3D_ROADMAP.md`](ANIMATION_3D_ROADMAP.md), [`AFIRE_EDITOR_PLAN.md`](AFIRE_EDITOR_PLAN.md), [`SCENE_AND_RENDERING_GAPS.md`](SCENE_AND_RENDERING_GAPS.md), [`WATER_ROADMAP.md`](WATER_ROADMAP.md), [`FOLIAGE_ROADMAP.md`](FOLIAGE_ROADMAP.md), [`VFX_ROADMAP.md`](VFX_ROADMAP.md).

## 10. Engineering checklist (every change)

- [ ] Original OOP/SOLID; clear interfaces at boundaries
- [ ] Library gaps fixed in owning repo first
- [ ] Runtime generators preferred over Studio-only hacks
- [ ] New regression tests; existing suites still green
- [ ] Hand-authored C++/C# paths still build and run without Agent
- [ ] Memory/latency rules respected
- [ ] Change stays parallel-friendly (additive, flagged, no unrelated roadmap blockage)
- [ ] Progress doc updated ([`AFIRE_AI_NATIVE_PROGRESS.md`](AFIRE_AI_NATIVE_PROGRESS.md))
- [ ] No secrets or absolute home paths committed

---

## 11. Privacy

- API keys and cloud URLs: environment / user settings only.
- See [`PATHS_AND_PRIVACY.md`](PATHS_AND_PRIVACY.md). Run `./tools/check-paths-privacy.sh` before push when available.
