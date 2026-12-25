/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include <OvCore/AssetSystem/AssetType.h>

namespace tinyxml2
{
	class XMLDocument;
	class XMLElement;
}

namespace OvCore::AssetSystem
{
	/**
	* Defines where an asset lives.
	* Engine assets are read-only and shipped with the engine, project assets belong to the game project.
	*/
	enum class EAssetOrigin : int
	{
		PROJECT = 0,
		ENGINE = 1
	};

	/**
	* Returns the canonical name of an asset origin (Used for serialization).
	* @param p_origin
	*/
	std::string_view GetAssetOriginName(EAssetOrigin p_origin);

	/**
	* Returns the asset origin matching the given canonical name.
	* @param p_name
	*/
	EAssetOrigin GetAssetOriginFromName(std::string_view p_name);

	/**
	* Holds everything the asset database knows about a single asset.
	* The GUID is the stable identity of the asset: paths are just a location and can change,
	* which is why every cross-asset reference is stored as a GUID.
	*/
	struct AssetMetadata
	{
		/** Current version of the metadata/importer format */
		static constexpr uint32_t kImporterVersion = 1;

		/** Stable identifier of the asset */
		uint64_t guid = 0;

		/** Path relative to the origin root, using generic separators and a lowercase extension */
		std::string relativePath;

		/** Where the asset comes from */
		EAssetOrigin origin = EAssetOrigin::PROJECT;

		/** Kind of data held by the asset */
		EAssetType type = EAssetType::UNKNOWN;

		/** Size of the asset file, in bytes */
		uint64_t size = 0;

		/** Last modification time of the asset file (implementation defined clock) */
		uint64_t lastWriteTime = 0;

		/** Hash of the asset content. Used to detect real changes (A touched file with the same content is not a change) */
		uint64_t contentHash = 0;

		/** GUIDs of the assets referenced by this asset */
		std::vector<uint64_t> dependencies;

		/** GUIDs referenced by this asset that are not present in the database */
		std::vector<uint64_t> unresolvedGUIDs;

		/** Resource paths referenced by this asset that could not be resolved to an asset */
		std::vector<std::string> unresolvedReferences;

		/** True if the asset was added after the database initialization */
		bool isNew = false;

		/**
		* Returns true if the metadata can be used to identify an asset
		*/
		bool IsValid() const;

		/**
		* Returns the resource path of the asset.
		* Engine assets are prefixed with ':' (e.g. ":Models/Cube.fbx"), project assets are not.
		*/
		std::string GetResourcePath() const;

		/**
		* Returns the absolute path of the asset, given its origin root
		* @param p_projectRoot
		* @param p_engineRoot
		*/
		std::filesystem::path GetAbsolutePath(
			const std::filesystem::path& p_projectRoot,
			const std::filesystem::path& p_engineRoot
		) const;

		/**
		* Writes the metadata into a .meta document
		* @param p_doc
		* @param p_parent
		*/
		void Serialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_parent) const;

		/**
		* Reads the metadata from a .meta document
		* @param p_element
		*/
		bool Deserialize(const tinyxml2::XMLElement& p_element);

		/**
		* Returns true if both metadata refers to the same asset with the same identity
		* @param p_other
		*/
		bool operator==(const AssetMetadata& p_other) const;

		/**
		* Returns true if the two metadata differ in a way that requires a re-import
		* @param p_other
		*/
		bool HasContentChanged(const AssetMetadata& p_other) const;
	};

	/**
	* Computes a 64-bit FNV-1a hash of the given file content
	* @param p_path
	*/
	uint64_t ComputeFileHash(const std::filesystem::path& p_path);

	/**
	* Returns a normalized version of the given path (Generic separators, no leading './', lowercase extension)
	* @param p_path
	*/
	std::string NormalizeRelativePath(const std::string& p_path);

	/**
	* Returns true if the given resource path is an engine resource path (Starting with ':')
	* @param p_resourcePath
	*/
	bool IsEngineResourcePath(std::string_view p_resourcePath);
}
