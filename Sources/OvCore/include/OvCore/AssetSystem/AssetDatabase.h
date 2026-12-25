/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <OvTools/Eventing/Event.h>

#include <OvCore/AssetSystem/AssetMetadata.h>

namespace OvCore::AssetSystem
{
	/**
	* The asset database is the single source of truth for everything the editor and the runtime
	* know about project and engine assets.
	*
	* Responsibilities:
	* - Assign and persist a stable GUID to every asset through sidecar .meta files
	* - Map GUIDs to paths and paths to GUIDs
	* - Maintain the dependency graph between assets (Who references what)
	* - Detect structural problems (Missing references, duplicated GUIDs, cycles, orphan meta files)
	* - Cache the whole index on disk so a cold start does not require rescanning every file
	*
	* The database is not thread-safe: refresh and mutations must happen on the same thread.
	*/
	class AssetDatabase
	{
	public:
		/** Version of the database cache format */
		static constexpr uint32_t kDatabaseVersion = 1;

		/** Extension of the sidecar files holding an asset identity */
		static constexpr std::string_view kMetaExtension = ".meta";

		/** Name of the cache file, stored at the root of the project assets folder */
		static constexpr std::string_view kDatabaseFileName = ".ovassetdb";

		/**
		* Defines how a refresh behaves.
		* Refreshing without dependency scanning is much faster and is used when only the identity
		* of the assets matters (e.g. the asset browser).
		*/
		struct RefreshOptions
		{
			/** Generate a .meta file when an asset has none */
			bool generateMissingMetadata = true;

			/** Scan text assets to rebuild the dependency graph */
			bool scanDependencies = true;

			/** Drop assets whose file no longer exists */
			bool removeMissingAssets = true;
		};

		/**
		* Result of a refresh, also used to notify listeners of what changed.
		*/
		struct RefreshReport
		{
			std::vector<std::string> added;
			std::vector<std::string> modified;
			std::vector<std::string> removed;
			std::vector<std::string> warnings;
			double durationMs = 0.0;
			size_t assetCount = 0;
			bool succeeded = false;
			std::string error;

			/**
			* Returns true if the refresh added, modified or removed at least one asset
			*/
			bool HasChanges() const;
		};

		/**
		* A GUID reference pointing to an asset that does not exist in the database.
		*/
		struct MissingReference
		{
			uint64_t ownerGUID = 0;
			std::string ownerPath;
			uint64_t missingGUID = 0;
			std::string missingPath;
		};

		/**
		* Global integrity report of the asset database.
		*/
		struct ValidationReport
		{
			std::vector<MissingReference> missingReferences;
			std::vector<std::string> unresolvedPaths;
			std::vector<std::string> duplicateGUIDs;
			std::vector<std::string> orphanMetadata;
			std::vector<std::string> cycles;

			/**
			* Returns true if no error was found (Warnings such as orphan meta files do not invalidate the database)
			*/
			bool IsValid() const;

			/**
			* Returns a human readable summary of the report
			*/
			std::string ToString() const;
		};

		/**
		* Creates an asset database for the given roots.
		* @param p_projectAssetsRoot (Folder containing the project assets)
		* @param p_engineAssetsRoot (Optional folder containing the engine assets. Engine assets are read-only)
		*/
		AssetDatabase(
			const std::filesystem::path& p_projectAssetsRoot,
			const std::filesystem::path& p_engineAssetsRoot = {}
		);

		/**
		* Destructor
		*/
		~AssetDatabase();

		AssetDatabase(const AssetDatabase&) = delete;
		AssetDatabase& operator=(const AssetDatabase&) = delete;

		/**
		* Loads the cache (if any) and performs a first full refresh.
		* Returns true if the database is usable.
		*/
		bool Initialize();

		/**
		* Drops every in-memory data. The database must be initialized again to be usable.
		*/
		void Clear();

		/**
		* Returns true if the database has been initialized
		*/
		bool IsInitialized() const;

		/**
		* Scans the project and engine asset folders and updates the database.
		* @param p_options
		*/
		RefreshReport Refresh();

		/**
		* Scans the project and engine asset folders and updates the database.
		* @param p_options
		*/
		RefreshReport Refresh(const RefreshOptions& p_options);

		/**
		* Re-imports a single asset (Recomputes its hash and dependencies).
		* A .meta file is generated if the asset has none.
		* @param p_relativePath
		* @param p_origin
		*/
		bool ImportAsset(const std::string& p_relativePath, EAssetOrigin p_origin);

		/**
		* Moves (or renames) an asset on disk and preserves its GUID.
		* Engine assets cannot be moved.
		* @param p_guid
		* @param p_newRelativePath
		*/
		bool MoveAsset(uint64_t p_guid, const std::string& p_newRelativePath);

		/**
		* Removes an asset from the database.
		* @param p_guid
		* @param p_deleteFile (Also delete the asset and its .meta file from disk)
		*/
		bool DeleteAsset(uint64_t p_guid, bool p_deleteFile = false);

		/**
		* Writes the database index to its cache file
		*/
		bool SaveCache() const;

		/**
		* Reads the database index from its cache file
		*/
		bool LoadCache();

		/**
		* Returns the metadata of the asset identified by the given GUID (Or nullptr on failure)
		* @param p_guid
		*/
		const AssetMetadata* GetMetadata(uint64_t p_guid) const;

		/**
		* Returns the metadata of the asset at the given path (Or nullptr on failure)
		* @param p_relativePath
		* @param p_origin
		*/
		const AssetMetadata* GetMetadata(const std::string& p_relativePath, EAssetOrigin p_origin) const;

		/**
		* Returns the metadata of the asset identified by the given resource path (Or nullptr on failure)
		* Engine resource paths start with ':'
		* @param p_resourcePath
		*/
		const AssetMetadata* GetMetadataByResourcePath(const std::string& p_resourcePath) const;

		/**
		* Returns the GUID of the asset at the given resource path (Or 0 on failure)
		* @param p_resourcePath
		*/
		uint64_t GetGUID(const std::string& p_resourcePath) const;

		/**
		* Returns the resource path of the asset identified by the given GUID (Or std::nullopt on failure)
		* @param p_guid
		*/
		std::optional<std::string> GetResourcePath(uint64_t p_guid) const;

		/**
		* Returns the absolute path of the asset identified by the given GUID (Or an empty path on failure)
		* @param p_guid
		*/
		std::filesystem::path GetAbsolutePath(uint64_t p_guid) const;

		/**
		* Returns every asset known by the database
		*/
		const std::vector<AssetMetadata>& GetAssets() const;

		/**
		* Returns every asset of the given type
		* @param p_type
		*/
		std::vector<const AssetMetadata*> GetAssetsOfType(EAssetType p_type) const;

		/**
		* Returns the direct dependencies of the given asset
		* @param p_guid
		*/
		std::vector<uint64_t> GetDependencies(uint64_t p_guid) const;

		/**
		* Returns the assets directly referencing the given asset
		* @param p_guid
		*/
		std::vector<uint64_t> GetDependents(uint64_t p_guid) const;

		/**
		* Returns every asset reachable from the given asset through references (Cycle safe)
		* @param p_guid
		* @param p_includeRoot (Include the given asset in the result)
		*/
		std::vector<uint64_t> GetDependencyClosure(uint64_t p_guid, bool p_includeRoot = false) const;

		/**
		* Returns true if the given asset references (directly or not) the potential dependency
		* @param p_asset
		* @param p_potentialDependency
		*/
		bool DependsOn(uint64_t p_asset, uint64_t p_potentialDependency) const;

		/**
		* Returns the project assets root
		*/
		const std::filesystem::path& GetProjectRoot() const;

		/**
		* Returns the engine assets root
		*/
		const std::filesystem::path& GetEngineRoot() const;

		/**
		* Returns the path of the .meta file of the given asset (Or an empty path on failure)
		* @param p_guid
		*/
		std::filesystem::path GetMetadataPath(uint64_t p_guid) const;

		/**
		* Returns the path of the database cache file
		*/
		std::filesystem::path GetDatabasePath() const;

		/**
		* Returns the absolute path of the given relative path, according to the given origin
		* @param p_relativePath
		* @param p_origin
		*/
		std::filesystem::path GetAbsolutePath(const std::string& p_relativePath, EAssetOrigin p_origin) const;

		/**
		* Verifies the integrity of the database (Missing references, cycles, duplicated GUIDs...)
		*/
		ValidationReport Validate() const;

	public:
		/* Events triggered when the database content changes */
		OvTools::Eventing::Event<const AssetMetadata&>		AssetImportedEvent;
		OvTools::Eventing::Event<const AssetMetadata&>		AssetModifiedEvent;
		OvTools::Eventing::Event<const std::string&, EAssetOrigin> AssetRemovedEvent;
		OvTools::Eventing::Event<const RefreshReport&>		RefreshedEvent;

	private:
		struct ScanState;

		void ScanOrigin(
			EAssetOrigin p_origin,
			const RefreshOptions& p_options,
			const std::unordered_map<std::string, AssetMetadata>& p_previous,
			ScanState& p_state
		);
		bool ReadOrCreateMetadata(const std::filesystem::path& p_absolutePath, const std::string& p_relativePath, EAssetOrigin p_origin, bool p_generateMetadata, RefreshReport& p_report, uint64_t& p_guid);
		void WriteMetadata(const std::filesystem::path& p_absolutePath, const AssetMetadata& p_metadata) const;
		void ResolveDependencies(
			const RefreshOptions& p_options,
			const std::vector<size_t>& p_assetsToScan,
			RefreshReport& p_report
		);
		void RebuildIndexes();
		std::optional<uint64_t> ResolveResourcePath(const std::string& p_resourcePath) const;
		uint64_t GenerateUniqueGUID() const;
		static std::string MakeIndexKey(const std::string& p_relativePath, EAssetOrigin p_origin);

	private:
		std::filesystem::path m_projectRoot;
		std::filesystem::path m_engineRoot;
		std::vector<AssetMetadata> m_assets;
		std::unordered_map<uint64_t, size_t> m_guidToIndex;
		std::unordered_map<std::string, size_t> m_pathToIndex;
		std::unordered_map<uint64_t, std::vector<uint64_t>> m_reverseDependencies;
		std::vector<std::string> m_duplicateGUIDs;
		bool m_initialized = false;
	};
}
