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
#include <vector>

#include <OvCore/BuildSystem/BuildSettings.h>

namespace OvCore::BuildSystem
{
	/**
	* Description of an asset packaged by the build.
	*/
	struct BuildManifestAsset
	{
		uint64_t guid = 0;
		std::string path;
		std::string type;
		uint64_t size = 0;
	};

	/**
	* The manifest is the contract between the build pipeline and the runtime.
	*
	* The generated game reads it to know the entry scene, the asset table (GUID -> path)
	* and the versions it was built with, which makes save files and patches verifiable.
	*/
	struct BuildManifest
	{
		/** Current version of the manifest format */
		static constexpr uint32_t kFormatVersion = 1;

		/** Name of the manifest file in the build folder */
		static constexpr std::string_view kFileName = "Data/build.manifest";

		uint32_t formatVersion = kFormatVersion;
		std::string projectName;
		std::string engineVersion;
		std::string configuration;
		std::string platform;
		std::string startScene;
		std::string buildTimestamp;

		std::vector<BuildManifestAsset> assets;
		std::vector<BuildManifestAsset> engineAssets;

		/**
		* Returns the number of assets described by the manifest
		*/
		size_t GetAssetCount() const;

		/**
		* Returns the asset identified by the given GUID (Or nullptr on failure)
		* @param p_guid
		*/
		const BuildManifestAsset* FindAsset(uint64_t p_guid) const;

		/**
		* Writes the manifest at the given path
		* @param p_path
		*/
		bool WriteToFile(const std::filesystem::path& p_path) const;

		/**
		* Reads a manifest from the given path
		* @param p_path
		*/
		static std::optional<BuildManifest> ReadFromFile(const std::filesystem::path& p_path);
	};
}
