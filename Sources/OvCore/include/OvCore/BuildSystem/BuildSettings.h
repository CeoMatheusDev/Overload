/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace OvCore::BuildSystem
{
	/**
	* Defines how a project is compiled.
	*/
	enum class EBuildConfiguration : int
	{
		DEBUG = 0,
		RELEASE,
		PUBLISH
	};

	/**
	* Returns the canonical name of a build configuration
	* @param p_configuration
	*/
	std::string_view GetBuildConfigurationName(EBuildConfiguration p_configuration);

	/**
	* Returns the build configuration matching the given name
	* @param p_name
	*/
	EBuildConfiguration GetBuildConfigurationFromName(std::string_view p_name);

	/**
	* Returns the version of the engine, as defined at compile time
	*/
	std::string_view GetEngineVersion();

	/**
	* Returns the platform name of the current binary ("windows_x64", "linux_x64"...)
	*/
	std::string_view GetPlatformName();

	/**
	* Returns the extension of an executable on the current platform ("" or ".exe")
	*/
	std::string_view GetExecutableExtension();

	/**
	* Everything the build pipeline needs to package a project.
	* The settings are intentionally free of editor concepts so the pipeline can also be
	* driven from a command line tool or from a CI job.
	*/
	struct BuildSettings
	{
		/** Name of the project */
		std::string projectName = "Game";

		/** Name of the produced executable (Without its extension) */
		std::string executableName = "Game";

		/** Configuration to package */
		EBuildConfiguration configuration = EBuildConfiguration::RELEASE;

		/** Folder receiving the standalone game */
		std::filesystem::path outputDirectory;

		/** Root folder of the project */
		std::filesystem::path projectRoot;

		/** Folder containing the project assets */
		std::filesystem::path projectAssetsPath;

		/** Folder containing the engine assets */
		std::filesystem::path engineAssetsPath;

		/** Folder containing the engine binaries (The "Builder" folder of the engine) */
		std::filesystem::path binariesPath;

		/** Name of the engine executable found in the binaries folder */
		std::string binaryName = "OvGame";

		/** Resource path of the entry scene */
		std::string startScene;

		/** Project settings written to Data/User/Game.ini */
		std::map<std::string, std::string> projectSettings;

		/** Relative asset paths containing one of these substrings are ignored */
		std::vector<std::string> excludedPatterns;

		/** Removes the output folder before building */
		bool cleanOutputDirectory = true;

		/** Packages the engine assets into Data/Engine */
		bool includeEngineAssets = true;

		/** Treats missing engine binaries as a warning instead of an error */
		bool allowMissingBinaries = false;

		/** Overwrites files that already exist in the output folder */
		bool overwriteExistingFiles = true;

		/** Writes the build report next to the manifest */
		bool writeReport = true;

		/**
		* Returns true if the settings are complete enough to start a build.
		* @param p_error (Output: reason of the failure)
		*/
		bool IsValid(std::string& p_error) const;

		/**
		* Returns the file name of the produced executable (Including the platform extension)
		*/
		std::string GetExecutableFileName() const;

		/**
		* Returns the file name of the engine executable found in the binaries folder
		*/
		std::string GetSourceBinaryFileName() const;

		/**
		* Returns true if the given relative asset path is excluded from the build
		* @param p_relativePath
		*/
		bool IsExcluded(const std::string& p_relativePath) const;
	};
}
