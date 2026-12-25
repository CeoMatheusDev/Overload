/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <OvCore/AssetSystem/AssetType.h>

namespace OvCore::AssetSystem
{
	/**
	* Raw references extracted from an asset file before any resolution is done.
	*/
	struct ScannedReferences
	{
		/** GUIDs explicitly stored in the asset (Any XML attribute or text node named "*guid") */
		std::vector<uint64_t> guids;

		/** Resource paths stored in the asset (Engine paths keep their leading ':') */
		std::vector<std::string> resourcePaths;

		/** True if the file was actually parsed (False for binary assets) */
		bool scanned = false;
	};

	/**
	* Extracts the references held by a text asset.
	* XML assets (scenes, prefabs, materials, animations) are walked node by node,
	* scripts are scanned for quoted resource paths.
	* The scanner is the only place that knows how references are written on disk,
	* which means supporting a new format only requires extending this class.
	*/
	class AssetDependencyScanner
	{
	public:
		/** Maximum number of bytes read while scanning a text asset */
		static constexpr size_t kMaxScanSize = 8 * 1024 * 1024;

		AssetDependencyScanner() = delete;

		/**
		* Returns every reference found in the given asset
		* @param p_absolutePath
		* @param p_type
		*/
		static ScannedReferences Scan(const std::filesystem::path& p_absolutePath, EAssetType p_type);

		/**
		* Returns true if the given string is a resource path the engine can resolve
		* (e.g. ":Models/Cube.fbx", "Assets/Scenes/Main.ovscene")
		* @param p_value
		* @param p_normalizedPath (Output: path with generic separators, without the engine prefix)
		*/
		static bool TryExtractResourcePath(const std::string& p_value, std::string& p_normalizedPath);

		/**
		* Returns true if the given attribute name holds a GUID
		* @param p_attributeName
		*/
		static bool IsGUIDAttribute(const char* p_attributeName);
	};
}
