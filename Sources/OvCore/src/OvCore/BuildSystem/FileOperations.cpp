/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <system_error>

#include <OvCore/BuildSystem/FileOperations.h>

OvCore::BuildSystem::FileOperations::CopyStats OvCore::BuildSystem::FileOperations::CopyDirectory(
	const std::filesystem::path& p_source,
	const std::filesystem::path& p_destination,
	const FileFilter& p_filter,
	bool p_overwrite
)
{
	CopyStats stats;

	if (!std::filesystem::exists(p_source))
	{
		return stats;
	}

	std::error_code error;

	for (const auto& entry : std::filesystem::recursive_directory_iterator(p_source, std::filesystem::directory_options::skip_permission_denied, error))
	{
		if (error)
		{
			error.clear();
			continue;
		}

		const auto relativePath = entry.path().lexically_relative(p_source);

		if (entry.is_directory(error))
		{
			std::filesystem::create_directories(p_destination / relativePath, error);
			continue;
		}

		if (!entry.is_regular_file(error))
		{
			continue;
		}

		if (p_filter && !p_filter(relativePath))
		{
			continue;
		}

		const auto destinationPath = p_destination / relativePath;

		if (!CopyFile(entry.path(), destinationPath, p_overwrite))
		{
			stats.failedFiles.push_back(relativePath);
			continue;
		}

		++stats.filesCopied;
		stats.bytesCopied += static_cast<uint64_t>(entry.file_size(error));
	}

	return stats;
}

bool OvCore::BuildSystem::FileOperations::CopyFile(
	const std::filesystem::path& p_source,
	const std::filesystem::path& p_destination,
	bool p_overwrite
)
{
	std::error_code error;

	if (p_destination.has_parent_path())
	{
		std::filesystem::create_directories(p_destination.parent_path(), error);
	}

	if (!p_overwrite && std::filesystem::exists(p_destination))
	{
		return false;
	}

	const auto options = p_overwrite
		? std::filesystem::copy_options::overwrite_existing
		: std::filesystem::copy_options::none;

	std::filesystem::copy_file(p_source, p_destination, options, error);

	return !error;
}

uint64_t OvCore::BuildSystem::FileOperations::GetDirectorySize(const std::filesystem::path& p_directory)
{
	uint64_t size = 0;

	if (!std::filesystem::exists(p_directory))
	{
		return size;
	}

	std::error_code error;

	for (const auto& entry : std::filesystem::recursive_directory_iterator(p_directory, std::filesystem::directory_options::skip_permission_denied, error))
	{
		if (error)
		{
			error.clear();
			continue;
		}

		if (entry.is_regular_file(error))
		{
			size += static_cast<uint64_t>(entry.file_size(error));
		}
	}

	return size;
}

size_t OvCore::BuildSystem::FileOperations::GetFileCount(const std::filesystem::path& p_directory)
{
	size_t count = 0;

	if (!std::filesystem::exists(p_directory))
	{
		return count;
	}

	std::error_code error;

	for (const auto& entry : std::filesystem::recursive_directory_iterator(p_directory, std::filesystem::directory_options::skip_permission_denied, error))
	{
		if (error)
		{
			error.clear();
			continue;
		}

		if (entry.is_regular_file(error))
		{
			++count;
		}
	}

	return count;
}

bool OvCore::BuildSystem::FileOperations::Remove(const std::filesystem::path& p_path)
{
	std::error_code error;

	if (!std::filesystem::exists(p_path))
	{
		return true;
	}

	std::filesystem::remove_all(p_path, error);

	return !error;
}

bool OvCore::BuildSystem::FileOperations::EnsureDirectory(const std::filesystem::path& p_directory)
{
	if (p_directory.empty())
	{
		return true;
	}

	std::error_code error;
	std::filesystem::create_directories(p_directory, error);

	return !error || std::filesystem::is_directory(p_directory);
}
