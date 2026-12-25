# Overload runtime & editor systems

This document describes the five systems that were reworked: the actor model, the asset
database, prefabs, the editor architecture and the build pipeline. Everything listed here is
plain C++20 living in `OvCore` (runtime) and `OvEditor` (editor), with no editor dependency in
the runtime path.

## 1. Actors (GameObject)

`OvCore::ECS::Actor` is the entity of the engine. A scene owns actors, actors own components and
children.

* **Identity**: every actor carries a `uint64_t` GUID. Save files, prefabs and assets reference
  actors through GUIDs, never through names or pointers. The scene keeps an ID/GUID index so a
  lookup is O(1) (`Scene::FindActorByGUID`).
* **Hierarchy**: `SetParent` / `Unparent` are cycle-guarded (an actor can never be parented to one
  of its descendants). Destroying an actor destroys its hierarchy, and destroyed actors are
  collected at a safe point of the frame (`MarkAsDestroy` + `Scene::CollectGarbages`).
* **Lifecycle**: components receive `OnAwake`, `OnEnable`, `OnDisable`, `OnDestroy`, `OnUpdate`
  and `OnFixedUpdate`. `AComponent::IsEnabled` and `Actor::IsSelfActive` drive activation state.
* **Serialization**: components are serialized by type name into XML and rebuilt on load through
  `OvCore::ECS::ComponentRegistry` (name → factory + display name + priority). Adding a component
  type no longer requires touching the deserialization code:
  `ComponentRegistry::Register("MyComponent", "My Component", factory)`. `RegisterBuiltinComponents`
  registers every engine component.
* **Duplication**: `Scene::DuplicateActor` performs a real deep copy (components, children,
  prefab links and overrides) and attaches the copy to the same parent.

## 2. Asset database

`OvCore::AssetSystem::AssetDatabase` gives every asset a stable GUID and knows how assets depend
on each other.

* Metadata lives next to the asset (`<asset>.meta`), the cache in `.ovassetdb`.
* `Refresh` walks the project (`Assets/`) and engine (`EngineAssets/`) roots, generates missing
  metadata, rescans dependencies and reports added/modified/removed assets.
* Queries: `GetGUID`, `GetMetadata`, `GetMetadataByResourcePath`, `GetResourcePath`,
  `GetAbsolutePath`, `GetAssets`, `GetAssetsOfType`, `GetDependencies`, `GetDependents`,
  `GetDependencyClosure`, `DependsOn`.
* `Validate` reports missing references, unresolved paths, duplicated GUIDs, orphaned metadata and
  dependency cycles. The build pipeline uses it as a gate before packaging.
* Engine assets are addressed with a leading `:` (`:Textures/Cube.png`) so a project can never
  shadow an engine asset by accident.

## 3. Prefabs

Prefabs are reusable actor hierarchies stored as `.ovprefab` files.

* `PrefabAsset` owns a list of `PrefabNode`s (a snapshot of an actor: component data + children),
  `PrefabOperations` bridges assets and live actors.
* **Instances** remember their source (`Actor::GetPrefabSource`) and the GUID of the node they come
  from (`PrefabNodeGUID`). Overrides are stored on the instance as `PrefabOverride` entries
  (`MODIFIED`, `ADDED`, `REMOVED`) and are re-applied when the prefab is instantiated or updated.
* **Synchronization**: `PrefabOperations::SynchronizeInstance` reconciles an instance with its
  asset — existing nodes are refreshed (content + overrides), new nodes are created through a
  factory hook, obsolete nodes are destroyed and the hierarchy is rebuilt. It runs when a scene is
  loaded, when the user reverts an instance, and after a prefab is modified.
* Editor actions: `SaveActorAsPrefab`, `ApplyActorToPrefab` (instance → asset),
  `RevertActorToPrefab` (asset → instance, overrides dropped), `InstantiatePrefab`,
  `PrefabOperations::UnpackPrefab`.
* The asset path used by prefabs is resolved through `PrefabOperations::SetAssetPathResolver`, which
  the editor (`Core::Context`) and the game (`OvGame::Core::Game`) install at startup with the
  project/engine asset roots.

## 4. Editor architecture

The editor is built out of small, replaceable pieces:

* `OvEditor::Core::IEditorTool` — unit of functionality. A tool receives an `EditorToolHost`
  (`context`, `actions`, `panels`, `events`, `commands`, `layouts`, `tools`) and nothing else.
* `EditorToolRegistry` — owns the tools, keeps them ordered by priority, forwards `OnUpdate`/`OnDraw`
  and supports enabling/disabling them at runtime.
* `EditorEventBus` — typed publish/subscribe used to decouple panels and tools
  (`SelectionChangedEvent`, `SceneEvent`, `PlayModeEvent`, `AssetEvent`, `BuildFinishedEvent`,
  `ProjectOpenedEvent`). No tool needs a pointer to another tool.
* `CommandStack` — undo/redo with coalescing (`ICommand::CanMergeWith` / `MergeWith`), bound to
  `Ctrl+Z` / `Ctrl+Y` in the editor.
* `LayoutManager` — per-project docking layouts stored in
  `%APPDATA%/OverloadTech/OvEditor/Layouts/<project>`. The default layout shipped in
  `Config/layout.ini` seeds the project the first time, then every change is saved on exit.
  Available from the *Layout* menu (save / restore / reset).
* `OvEditor::Core::Tools::BuildTool` — the only place that knows how to build; the menu, shortcuts
  and any future automation just call `Build`. It prints pipeline messages to the console and
  publishes `BuildFinishedEvent`, which feeds the *Build Report* panel (Build → Open build report).

## 5. Build pipeline

`OvCore::BuildSystem` packages a project into a standalone game.

* `BuildSettings` — project/engine roots, output folder, configuration (`DEBUG`, `RELEASE`,
  `PUBLISH`), start scene, executable name, runtime settings (`Game.ini`), exclusion patterns.
* `BuildPipeline` — ordered `IBuildStage`s. The default pipeline runs:
  1. **Validate project** – settings, asset database validation, start scene, executable name.
  2. **Prepare output** – clean output, create `Data/User/Assets`, `Data/Engine`, write `Game.ini`.
  3. **Stage project assets** – copies everything (skipping `.meta`, `.ovassetdb`, dotfiles).
  4. **Stage engine assets** – copies the engine assets into `Data/Engine`.
  5. **Stage binaries** – copies the `Builder/<Configuration>` runtime and renames `OvGame` to the
     project executable name.
  6. **Write manifest** – `Data/build.manifest` (project name, versions, start scene, asset table
     with GUID/path/type/size).
  7. **Verify build** – executable, start scene, manifest and size/file counts.
* `BuildReport` – per-stage status, timing, files/bytes and severity-tagged messages;
  written as `Data/build_report.json` and `Data/build_summary.txt`.
* `BuildManifest::ReadFromFile` lets the runtime (or an updater) verify and address packaged assets
  by GUID.
* The pipeline has no editor dependency: it can be driven from a tool or CI job by filling
  `BuildSettings` and calling `BuildPipeline::CreateDefault().Run(context)`.

```cpp
OvCore::BuildSystem::BuildSettings settings;
settings.projectName = "MyGame";
settings.executableName = "MyGame";
settings.outputDirectory = "Build/Release";
settings.projectAssetsPath = "Assets";
settings.engineAssetsPath = "EngineAssets";
settings.binariesPath = "Builder/Release";
settings.startScene = "Scenes/Main.ovscene";

OvCore::BuildSystem::BuildContext context;
context.settings = settings;
context.assetDatabase = &assetDatabase;

const bool ok = OvCore::BuildSystem::BuildPipeline::CreateDefault().Run(context);
```

## Verifying the systems

The engine is normally built with premake/Visual Studio or the scripts in `Scripts/`.
The runtime-independent parts (asset database, build pipeline, manifest) can also be exercised
without a graphics context, which is what the CI-friendly pipeline design allows:

```cpp
OvCore::AssetSystem::AssetDatabase database{ "Assets", "EngineAssets" };
database.Refresh();                       // GUIDs + dependencies
database.Validate();                      // missing references, cycles, ...

OvCore::BuildSystem::BuildReport report;   // filled by the pipeline
```
