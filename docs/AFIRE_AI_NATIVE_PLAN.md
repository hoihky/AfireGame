# Afire AI-Native Transformation — Phased Plan

> **Architecture:** [`AFIRE_AGENT_ARCHITECTURE.md`](AFIRE_AGENT_ARCHITECTURE.md)  
> **Progress tracker:** [`AFIRE_AI_NATIVE_PROGRESS.md`](AFIRE_AI_NATIVE_PROGRESS.md)  
> **Forge baseline:** [`FORGE_ROADMAP.md`](FORGE_ROADMAP.md)

This is the implementation roadmap for AI-native asset authoring across **afire**, **afire-sharp**, **afire-studio**, and **SastrugiUI**.

---

## Build order (locked)

1. **Engine runtime** (Agent + LLM providers + bake pipelines + tests)  
2. **SastrugiUI docking** (library-first, no Studio workarounds)  
3. **Afire Studio Agent UI** on shared Agent API  
4. Broader modalities + hardening  

**AI and Studio remain optional** — C++/C# hand-authored games always work.

**Parallel programs:** This plan runs **in parallel** with other runtime roadmaps (physics, 3D animation completeness, water/foliage, editor, bindings, etc.). It must not serialize the whole engine schedule or block unrelated PRs. Shared surfaces stay additive and feature-flagged; see architecture §9.

---

## Generation domains

### Core art (in plan)

| Domain | Output / notes |
|--------|----------------|
| 3D meshes | ForgeLang → `.glb` → prefab / `WorldAssets` |
| Textures | Procedural maps; optional image-gen adapter later |
| Materials | PBR params + binds; draft `.afiremat` |
| VFX | `.afirevfx` / particle schemas |
| Scenes | Constrained ops → `.afirescene` |
| Sprites / atlases | 2D sheets + keys |
| 2D / 3D animation | Sprite clips; Forge Tier B / glTF clips |

### Explicitly included (were under-specified)

| Domain | Notes |
|--------|--------|
| Audio | SFX / loops via existing sound APIs |
| Tilemaps | TMX / `.afiremap` (2D levels) |
| World params | Terrain, foliage, water, sky/TOD schemas |
| Prefabs | Mesh + material + collider package |
| Collision extras | With mesh/prefab bake |
| LOD / variants | Consistency + memory-friendly preview |
| Environment volumes | Fog, post, IBL presets |

### Later / separate tracks

Shader graphs, dialogue/quests, gameplay AI (BT/GOAP), HUD layout, navmesh-as-primary, multiplayer.

---

## Phases

### Phase A — Contracts + LLM providers (runtime)

- `include/afire/agent/`, `src/afire/agent/`: jobs, modalities, `IAgentLlmProvider`, `LlmProviderFactory`, queue
- **`LocalLlamaCppProvider`** default `http://localhost:9931`
- **`HttpCloudLlmProvider`** (env-configured)
- Adapt Forge prompt providers; `assets/generated/...` + `*.afiregen.json`
- Tests: factory default=local, mocked HTTP, Passthrough CI; optional live `:9931` labeled test

### Phase B — Mesh bake vertical (runtime)

- `AgentJob(Mesh)` → LLM → Forge → glb → import
- AfireEditor reference panel for bake without Studio viewport
- Extend `tests/forge/*` + agent mesh tests; demo #33 / glTF import still pass

### Phase C — Texture / material / VFX / audio / world params (runtime)

- Shared `IAssetBakePipeline`; schema-validated JSON → bake
- Tests per modality; no Studio dependency

### Phase D — SastrugiUI docking (library-first)

- Robust dock persist/restore, document well, splitters
- Sastrugi tests; then Studio shell adopts dock clients

### Phase E — Studio host + Agent UI

- Expand `afirestudio_host_*` submit/poll/accept/reject
- Docked Agent pane; same engine Agent API as AfireEditor
- Exit: Studio prompt → on-disk assets → Accept → catalog/scene

### Phase F — Scene / tilemap / prefab / sprites / animation

- Scene ops + `IEditorCommand` undo; tilemap; prefab compose; sprites/anim; LOD/variants
- Serialization / validation tests

### Phase G — Hardening

- Cancel/cache/metering; optional image-gen behind texture interface
- Selective C# consumption APIs; Studio local/cloud setting (default local)
- Game interop unbroken

---

## Repo ownership

| Repo | Owns |
|------|------|
| **afire** | Agent, providers, generators, import, AfireEditor reference UI, these docs, C++ tests |
| **SastrugiUI** | Docking / chrome before Studio Agent layout |
| **afire-studio** | Agent UX, NativeHost, docked workspace |
| **afire-sharp** | Additive runtime consumption only |

---

## First implementation slice

0. Docs (architecture + plan + progress + sibling pointers) — **this milestone**  
1. Agent contracts + provenance schema  
2. Local + Cloud LLM providers  
3. Mesh `AgentJob` bake/import + Forge wiring  
4. Regression tests; existing paths green; update progress  

Next: Phase D docking → Phase E Studio Agent pane.

---

## Parallelism notes

| Peer track (examples) | Interaction with AI-native |
|----------------------|----------------------------|
| Physics plans | Independent unless a bake emits colliders — then consume **stable** physics APIs only |
| 3D animation completeness | Forge Tier B / clip library may **optionally** use new clip APIs when ready; mesh Tier A does not wait |
| Water / foliage / terrain | World-param modality fills existing component schemas; does not own those systems |
| Afire Editor plan | Shared Agent API; editor panel can land without waiting for Studio viewport |
| C# bindings coverage | Games stay code-first; Agent stays off `AfireInterop` until an explicit additive pass |

## Non-goals (near term)

- Replacing all DCC tools  
- LLM inside Vulkan frame loop  
- Editor/AI APIs inside `AfireScriptHost` game loads  
- Photoreal image-gen as first texture path  
- Forcing any game project to enable Agent or Studio  
- Stopping or delaying unrelated runtime roadmaps to “finish AI first”  
