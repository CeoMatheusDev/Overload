/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace OvCore::BuildSystem::FileOperations
{
	/**
	* Statistics returned by a directory copy.
	*/
	struct CopyStats
	{
		size_t filesCopied = 0;
		uint64_t bytesCopied = 0;
		std::vector<std::filesystem::path> failedFiles;
	};

	/**
	* Filter invoked for every file of a directory copy.
	* Returning false skips the file.
	*/
	using FileFilter = std::function<bool(const std::filesystem::path& p_relativePath)>;

	/**
	* Recursively copies a directory.
	* @param p_source
	* @param p_destination
	* @param p_filter (Optional)
	* @param p_overwrite
	*/
	CopyStats CopyDirectory(
		const std::filesystem::path& p_source,
		const std::filesystem::path& p_destination,
		const FileFilter& p_filter = {},
		bool p_overwrite = true
	);

	/**
	* Copies a single file, creating the destination folder when needed
	* @param p_source
	* @param p_destination
	* @param p_overwrite
	*/
	bool CopyFile(const std::filesystem::path& p_source, const std::filesystem::path& p_destination, bool p_overwrite = true);

	/**
	* Returns the total size of the files of a directory (Recursively)
	* @param p_directory
	*/
	uint64_t GetDirectorySize(const std::filesystem::path& p_directory);

	/**
	* Returns the number of files of a directory (Recursively)
	* @param p_directory
	*/
	size_t GetFileCount(const std::filesystem::path& p_directory);

	/**
	* Removes a file or a directory (Recursively). Returns true on success.
	* @param p_path
	*/
	bool Remove(const std::filesystem::path& p_path);

	/**
	* Creates the given directory (And its parents)
	* @param p_directory
	*/
	bool EnsureDirectory(const std::filesystem::path& p_directory);
}
