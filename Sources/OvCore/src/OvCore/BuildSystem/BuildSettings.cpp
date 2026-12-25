/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>

#include <OvCore/BuildSystem/BuildSettings.h>

namespace
{
	constexpr std::array<std::string_view, 3> kConfigurationNames = { "Debug", "Release", "Publish" };
}

std::string_view OvCore::BuildSystem::GetBuildConfigurationName(EBuildConfiguration p_configuration)
{
	const auto index = static_cast<size_t>(p_configuration);
	return index < kConfigurationNames.size() ? kConfigurationNames[index] : "Release";
}

OvCore::BuildSystem::EBuildConfiguration OvCore::BuildSystem::GetBuildConfigurationFromName(std::string_view p_name)
{
	for (size_t index = 0; index < kConfigurationNames.size(); ++index)
	{
		if (kConfigurationNames[index] == p_name)
		{
			return static_cast<EBuildConfiguration>(index);
		}
	}

	return EBuildConfiguration::RELEASE;
}

std::string_view OvCore::BuildSystem::GetEngineVersion()
{
#if defined(OVERLOAD_VERSION)
	return OVERLOAD_VERSION;
#else
	return "0.0.0";
#endif
}

std::string_view OvCore::BuildSystem::GetPlatformName()
{
#if defined(_WIN32)
	return "windows_x64";
#elif defined(__APPLE__)
	return "macos_x64";
#else
	return "linux_x64";
#endif
}

std::string_view OvCore::BuildSystem::GetExecutableExtension()
{
#if defined(_WIN32)
	return ".exe";
#else
	return "";
#endif
}

bool OvCore::BuildSystem::BuildSettings::IsValid(std::string& p_error) const
{
	if (projectName.empty())
	{
		p_error = "The project has no name.";
		return false;
	}

	if (executableName.empty())
	{
		p_error = "The executable name is empty.";
		return false;
	}

	if (outputDirectory.empty())
	{
		p_error = "No output directory was provided.";
		return false;
	}

	if (projectAssetsPath.empty() || !std::filesystem::exists(projectAssetsPath))
	{
		p_error = "The project assets folder does not exist: \"" + projectAssetsPath.string() + "\".";
		return false;
	}

	if (includeEngineAssets && (engineAssetsPath.empty() || !std::filesystem::exists(engineAssetsPath)))
	{
		p_error = "The engine assets folder does not exist: \"" + engineAssetsPath.string() + "\".";
		return false;
	}

	if (startScene.empty())
	{
		p_error = "No start scene was selected.";
		return false;
	}

	const auto startScenePath = projectAssetsPath / std::filesystem::path{ startScene };

	if (!std::filesystem::exists(startScenePath))
	{
		p_error = "The start scene \"" + startScene + "\" does not exist in the project assets folder.";
		return false;
	}

	p_error.clear();
	return true;
}

std::string OvCore::BuildSystem::BuildSettings::GetExecutableFileName() const
{
	return executableName + std::string{ GetExecutableExtension() };
}

std::string OvCore::BuildSystem::BuildSettings::GetSourceBinaryFileName() const
{
	return binaryName + std::string{ GetExecutableExtension() };
}

bool OvCore::BuildSystem::BuildSettings::IsExcluded(const std::string& p_relativePath) const
{
	return std::any_of(excludedPatterns.begin(), excludedPatterns.end(), [&p_relativePath](const std::string& p_pattern)
	{
		return !p_pattern.empty() && p_relativePath.find(p_pattern) != std::string::npos;
	});
}
