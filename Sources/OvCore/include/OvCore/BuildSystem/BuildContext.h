/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>

#include <OvCore/BuildSystem/BuildReport.h>
#include <OvCore/BuildSystem/BuildSettings.h>

namespace OvCore::AssetSystem
{
	class AssetDatabase;
}

namespace OvCore::BuildSystem
{
	/**
	* Shared state of a build.
	*
	* Stages communicate through the context: they read the settings, fill the report and
	* register the assets they staged. Keeping the state in a value type makes a build
	* reproducible and testable without any editor dependency.
	*/
	struct BuildContext
	{
		/** Configuration of the build */
		BuildSettings settings;

		/** Everything that happened so far */
		BuildReport report;

		/** Optional asset database used to validate references and resolve GUIDs */
		AssetSystem::AssetDatabase* assetDatabase = nullptr;

		/** Optional cancellation predicate, polled between stages */
		std::function<bool()> isCancelled;

		/** Optional callback invoked after every stage */
		std::function<void(const BuildReport&)> progressCallback;

		/** Project assets included in the build (Resource path -> size in bytes) */
		std::map<std::string, uint64_t> stagedAssets;

		/** Engine assets included in the build (Resource path -> size in bytes) */
		std::map<std::string, uint64_t> stagedEngineAssets;

		/** Number of files processed by the stage currently running (Filled by the stages) */
		size_t stageFilesProcessed = 0;

		/** Number of bytes processed by the stage currently running (Filled by the stages) */
		uint64_t stageBytesProcessed = 0;

		/**
		* Returns true if the caller requested a cancellation
		*/
		bool IsCancellationRequested() const
		{
			return isCancelled && isCancelled();
		}
	};
}
