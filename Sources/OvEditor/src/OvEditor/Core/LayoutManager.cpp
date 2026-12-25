/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cctype>
#include <system_error>

#include <OvDebug/Logger.h>
#include <OvUI/Core/UIManager.h>
#include <OvEditor/Core/LayoutManager.h>

namespace
{
	constexpr std::string_view kLayoutExtension = ".ini";
}

OvEditor::Core::LayoutManager::LayoutManager(OvUI::Core::UIManager& p_uiManager) :
	m_uiManager{ p_uiManager },
	m_currentLayout{ kDefaultLayoutName }
{
}

void OvEditor::Core::LayoutManager::Initialize(
	const std::filesystem::path& p_layoutsRootFolder,
	const std::string& p_projectName,
	const std::filesystem::path& p_defaultLayoutPath,
	const std::string& p_preferredLayout
)
{
	m_layoutsRootFolder = p_layoutsRootFolder;
	m_projectName = SanitizeLayoutName(p_projectName.empty() ? "Untitled" : p_projectName);
	m_defaultLayoutPath = p_defaultLayoutPath;

	std::error_code error;
	std::filesystem::create_directories(GetProjectLayoutFolder(), error);

	if (!p_preferredLayout.empty() && LoadLayout(p_preferredLayout))
	{
		m_initialized = true;
		return;
	}

	if (LoadLayout(std::string{ kDefaultLayoutName }))
	{
		m_initialized = true;
		return;
	}

	if (!m_defaultLayoutPath.empty() && std::filesystem::exists(m_defaultLayoutPath))
	{
		m_uiManager.ResetLayout(m_defaultLayoutPath.string());
		m_currentLayout = kDefaultLayoutName;
		SaveLayout(m_currentLayout);
	}
	else
	{
		OVLOG_WARNING("No default editor layout was found at \"" + m_defaultLayoutPath.string() + "\".");
	}

	m_initialized = true;
}

bool OvEditor::Core::LayoutManager::SaveLayout(const std::string& p_name)
{
	const auto name = SanitizeLayoutName(p_name);

	if (name.empty())
	{
		return false;
	}

	const auto path = GetLayoutPath(name);

	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);

	m_uiManager.SaveLayout(path.string());

	/* Autosaves must follow the layout being used */
	m_uiManager.SetEditorLayoutSaveFilename(path.string());

	m_currentLayout = name;

	return std::filesystem::exists(path);
}

bool OvEditor::Core::LayoutManager::LoadLayout(const std::string& p_name)
{
	const auto path = GetLayoutPath(p_name);

	if (!std::filesystem::exists(path))
	{
		return false;
	}

	m_uiManager.ResetLayout(path.string());
	m_uiManager.SetEditorLayoutSaveFilename(path.string());
	m_currentLayout = SanitizeLayoutName(p_name);

	return true;
}

bool OvEditor::Core::LayoutManager::DeleteLayout(const std::string& p_name)
{
	const auto name = SanitizeLayoutName(p_name);
	const auto path = GetLayoutPath(name);

	if (!std::filesystem::exists(path))
	{
		return false;
	}

	std::error_code error;
	const bool removed = std::filesystem::remove(path, error);

	if (removed && m_currentLayout == name)
	{
		m_currentLayout = kDefaultLayoutName;
	}

	return removed;
}

bool OvEditor::Core::LayoutManager::ResetToDefaultLayout()
{
	if (m_defaultLayoutPath.empty() || !std::filesystem::exists(m_defaultLayoutPath))
	{
		OVLOG_WARNING("Cannot reset the layout: the default layout file is missing.");
		return false;
	}

	m_uiManager.ResetLayout(m_defaultLayoutPath.string());
	m_currentLayout = kDefaultLayoutName;

	return SaveLayout(m_currentLayout);
}

bool OvEditor::Core::LayoutManager::LayoutExists(const std::string& p_name) const
{
	return std::filesystem::exists(GetLayoutPath(p_name));
}

std::vector<std::string> OvEditor::Core::LayoutManager::GetLayoutNames() const
{
	std::vector<std::string> names;

	const auto folder = GetProjectLayoutFolder();

	if (!std::filesystem::exists(folder))
	{
		return names;
	}

	std::error_code error;

	for (const auto& entry : std::filesystem::directory_iterator(folder, std::filesystem::directory_options::skip_permission_denied, error))
	{
		if (error || !entry.is_regular_file(error))
		{
			continue;
		}

		if (entry.path().extension() == std::filesystem::path{ kLayoutExtension })
		{
			names.push_back(entry.path().stem().string());
		}
	}

	std::sort(names.begin(), names.end());

	return names;
}

const std::string& OvEditor::Core::LayoutManager::GetCurrentLayoutName() const
{
	return m_currentLayout;
}

std::filesystem::path OvEditor::Core::LayoutManager::GetLayoutPath(const std::string& p_name) const
{
	return GetProjectLayoutFolder() / (SanitizeLayoutName(p_name) + std::string{ kLayoutExtension });
}

std::filesystem::path OvEditor::Core::LayoutManager::GetProjectLayoutFolder() const
{
	return m_layoutsRootFolder / m_projectName;
}

bool OvEditor::Core::LayoutManager::IsInitialized() const
{
	return m_initialized;
}

void OvEditor::Core::LayoutManager::Shutdown()
{
	if (m_initialized)
	{
		SaveLayout(m_currentLayout);
		m_initialized = false;
	}
}

std::string OvEditor::Core::LayoutManager::SanitizeLayoutName(const std::string& p_name) const
{
	std::string sanitized;

	for (char character : p_name)
	{
		const auto unsignedCharacter = static_cast<unsigned char>(character);

		if (std::isalnum(unsignedCharacter) || character == ' ' || character == '-' || character == '_')
		{
			sanitized += character;
		}
	}

	while (!sanitized.empty() && sanitized.front() == ' ')
	{
		sanitized.erase(sanitized.begin());
	}

	if (sanitized.size() > 64)
	{
		sanitized.resize(64);
	}

	return sanitized;
}
