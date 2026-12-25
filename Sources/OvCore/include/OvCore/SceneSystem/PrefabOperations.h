/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>

#include <OvCore/SceneSystem/Prefab/PrefabAsset.h>
#include <OvCore/SceneSystem/Prefab/PrefabOverrides.h>

namespace OvCore::ECS
{
	class Actor;
}

namespace OvCore::SceneSystem
{
	/**
	* Bridges the prefab asset model with live actors.
	*
	* Every operation needed by the editor and the runtime is expressed here:
	* - Creating a prefab asset from a live hierarchy
	* - Instantiating a prefab (Including nested prefabs)
	* - Computing and applying overrides
	* - Propagating prefab changes to the instances while preserving their tweaks
	*/
	class PrefabOperations
	{
	public:
		/** Resolves a resource path (":Models/Cube.fbx") to an absolute path */
		using AssetPathResolver = std::function<std::filesystem::path(const std::string&)>;

		/**
		* Hooks used to reconcile a prefab instance with its asset.
		* They are optional: without them, missing nodes are reported and obsolete nodes are marked
		* for destruction, which is enough for the runtime.
		*/
		struct PrefabSyncOptions
		{
			/** Creates a new actor (Usually Scene::CreateActor) */
			std::function<ECS::Actor&(void)> createActor;

			/** Removes an actor that no longer exists in the prefab (Usually Scene::DestroyActor or MarkAsDestroy) */
			std::function<void(ECS::Actor&)> destroyActor;
		};

		PrefabOperations() = delete;

		/**
		* Defines the resolver used to locate prefab assets from their resource path.
		* It must be set once by the application (The editor and the game provide their own).
		* @param p_resolver
		*/
		static void SetAssetPathResolver(AssetPathResolver p_resolver);

		/**
		* Returns true if an asset path resolver has been defined
		*/
		static bool HasAssetPathResolver();

		/**
		* Resolves the given resource path (Returns an empty path when no resolver is available)
		* @param p_resourcePath
		*/
		static std::filesystem::path ResolveAssetPath(const std::string& p_resourcePath);

		/**
		* Builds a prefab asset from the given actor hierarchy.
		* Node GUIDs are generated (if needed) and assigned back to the actors, so the
		* hierarchy can immediately be linked to the created prefab.
		* @param p_rootActor
		*/
		static std::unique_ptr<PrefabAsset> CreatePrefabFromActor(ECS::Actor& p_rootActor);

		/**
		* Saves an actor hierarchy to a prefab file and links the hierarchy to it.
		* @param p_rootActor
		* @param p_outputPath
		* @param p_prefabSource (Resource path stored on the root actor. Defaults to the file name)
		*/
		static bool SaveToFile(
			ECS::Actor& p_rootActor,
			const std::filesystem::path& p_outputPath,
			const std::string& p_prefabSource = {}
		);

		/**
		* Loads a prefab asset from the given path (Returns nullptr on failure)
		* @param p_prefabPath
		* @param p_report (Optional)
		*/
		static std::unique_ptr<PrefabAsset> LoadPrefab(
			const std::filesystem::path& p_prefabPath,
			PrefabAsset::LoadReport* p_report = nullptr
		);

		/**
		* Set the root prefab source and remove redundant inherited sources from children.
		* @param p_rootActor
		* @param p_newRootPrefabSource
		*/
		static void SetRootPrefabSourceAndNormalizeChildren(
			ECS::Actor& p_rootActor,
			const std::string& p_newRootPrefabSource
		);

		/**
		* Instantiate a prefab file using the provided actor factory.
		* @param p_prefabPath
		* @param p_createActor
		*/
		static ECS::Actor* InstantiateFromFile(
			const std::filesystem::path& p_prefabPath,
			const std::function<ECS::Actor&(void)>& p_createActor
		);

		/**
		* Creates a snapshot of the given actor
		* @param p_actor
		*/
		static PrefabNodeSnapshot SnapshotActor(const ECS::Actor& p_actor);

		/**
		* Replaces the content of the given actor with the given snapshot.
		* The identity of the actor (ID, GUID, parent, prefab link and overrides) is preserved.
		* @param p_actor
		* @param p_snapshot
		*/
		static bool ApplySnapshot(ECS::Actor& p_actor, const PrefabNodeSnapshot& p_snapshot);

		/**
		* Computes the overrides that the given actor applies on top of its prefab.
		* Returns an empty set when the actor is not linked to a prefab that can be loaded.
		* @param p_actor
		*/
		static PrefabOverrides ComputeOverrides(const ECS::Actor& p_actor);

		/**
		* Recomputes and stores the overrides of every actor of the given hierarchy that comes from a prefab.
		* Called when the scene is serialized so the scene file always describes the instance tweaks.
		* @param p_instanceRoot
		*/
		static size_t UpdateOverrides(ECS::Actor& p_instanceRoot);

		/**
		* Applies the prefab asset and the stored overrides on the given actor.
		* This is what makes a prefab update visible on its instances without losing their tweaks.
		* @param p_actor
		*/
		static bool ApplyPrefabToActor(ECS::Actor& p_actor);

		/**
		* Applies prefab updates on the given hierarchy (Every actor linked to a prefab)
		* @param p_instanceRoot
		*/
		static size_t ApplyPrefabUpdates(ECS::Actor& p_instanceRoot);

		/**
		* Reconciles a prefab instance with its asset:
		* - Existing nodes are updated (Prefab content + stored overrides)
		* - Missing nodes are created when a creation hook is provided
		* - Nodes that no longer exist in the prefab are removed
		* - The hierarchy is rebuilt from the prefab
		* Returns the number of changes applied.
		* @param p_instanceRoot
		* @param p_options
		*/
		static size_t SynchronizeInstance(ECS::Actor& p_instanceRoot, const PrefabSyncOptions& p_options = {});

		/**
		* Removes every override of the given hierarchy and restores the prefab content.
		* @param p_instanceRoot
		*/
		static size_t RevertOverrides(ECS::Actor& p_instanceRoot);

		/**
		* Breaks the link between the given hierarchy and its prefab.
		* @param p_instanceRoot
		*/
		static void UnpackPrefab(ECS::Actor& p_instanceRoot);
	};
}
